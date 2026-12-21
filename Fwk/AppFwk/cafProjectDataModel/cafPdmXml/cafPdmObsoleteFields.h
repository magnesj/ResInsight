#pragma once

#include "cafAppEnum.h"
#include "cafPdmChildArrayField.h"
#include "cafPdmChildField.h"
#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmObsoleteStorage.h"
#include "cafPdmPtrField.h"
#include "cafPdmXmlObjectHandle.h"
#include "cafPdmXmlObjectHandleMacros.h"

#include <QString>

#include <functional>
#include <memory>
#include <mutex>
#include <type_traits>
#include <vector>

namespace caf
{
//==================================================================================================
/// Obsolete fields are fields that exist only to read old files. They live in a holder, not in the class
/// that owns them, so the class has no trace of them.
///
///   class MyClass_obsolete : public caf::PdmObsoleteFields<MyClass>
///   {
///   public:
///       explicit MyClass_obsolete( MyClass& owner );
///
///       caf::PdmField<double> m_oldSize;
///
///   protected:
///       void propagate( MyClass& owner, const caf::PdmReadContext& context ) override;
///   };
///
///   MyClass_obsolete::MyClass_obsolete( MyClass& owner )
///       : caf::PdmObsoleteFields<MyClass>( owner )
///   {
///       CAF_PDM_InitObsoleteField( owner, &m_oldSize, "OldSize", 0.0 );
///   }
///
///   CAF_PDM_REGISTER_OBSOLETE_FIELDS( MyClass, MyClass_obsolete, "2026.11" );
///
/// The fields use the real owner object as their owner, so relative references and ancestor lookups work as for
/// live fields. They are not part of fields(), so they are never written, shown, copied or scripted.
//==================================================================================================
template <typename Owner>
class PdmObsoleteFields : public PdmObsoleteFieldsBase
{
public:
    explicit PdmObsoleteFields( Owner& owner )
        : PdmObsoleteFieldsBase( owner )
    {
    }

protected:
    /// Called right after the top level read, before path distribution and reference resolution. Use only to move
    /// child objects from the holder into the live object tree (takeChild).
    virtual void restructure( Owner& owner ) {}

    /// Called after reference resolution, before any initAfterRead(). Move values, convert, and handle pointers.
    virtual void propagate( Owner& owner, const PdmReadContext& context ) {}

    Owner& owner() const { return *static_cast<Owner*>( ownerObject() ); }

    /// True if the keyword of the field was in the file
    bool isPresent( const PdmFieldHandle& field ) const
    {
        auto* storage = ownerObject()->obsoleteStorage();
        return storage && storage->presentFields.count( &field ) > 0;
    }

    template <typename T>
    void moveTo( const PdmField<T>& from, PdmField<T>& to ) const
    {
        to = from.v();
    }

    template <typename From, typename To, typename Function>
    void convert( const PdmField<From>& from, PdmField<To>& to, Function function ) const
    {
        to = function( from.v() );
    }

    template <typename T>
    void moveTo( const PdmPtrField<T*>& from, PdmPtrField<T*>& to ) const
    {
        to = from.value();
    }

    /// Moves the child object from the holder into the live tree. Use only in restructure().
    template <typename T>
    void takeChild( PdmChildField<T*>& from, PdmChildField<T*>& to ) const
    {
        T* child = from.value();
        if ( !child ) return;

        from.removeChild( child );
        to.setChildObject( child );
    }

    template <typename T>
    void takeChild( PdmChildField<T*>& from, PdmChildArrayField<T*>& to ) const
    {
        T* child = from.value();
        if ( !child ) return;

        from.removeChild( child );
        to.push_back( child );
    }

    template <typename T>
    void takeChild( PdmChildArrayField<T*>& from, PdmChildArrayField<T*>& to ) const
    {
        std::vector<T*> children;
        for ( size_t i = 0; i < from.size(); i++ )
        {
            children.push_back( from[i] );
        }

        from.clearWithoutDelete();
        for ( auto child : children )
        {
            if ( child ) to.push_back( child );
        }
    }

    /// Makes a copy of the child object, and puts the copy in the target field. The object is copied by XML
    /// serialization, so the copy is a normal object that is read from file.
    template <typename T>
    void copyChild( const PdmChildField<T*>& from, PdmChildField<T*>& to ) const
    {
        T* child = from.value();
        if ( !child ) return;

        auto* copy = dynamic_cast<T*>( xmlObj( child )->copyByXmlSerialization( PdmDefaultObjectFactory::instance() ) );
        if ( copy ) to.setChildObject( copy );
    }

private:
    void restructureOwner() final { restructure( owner() ); }
    void propagateOwner( const PdmReadContext& context ) final { propagate( owner(), context ); }
};

/// Returns the holder of the type for the object, or nullptr if the object has no such holder. The holder
/// exists only while the obsolete fields are migrated, so this is for use in propagate().
template <typename Holder>
Holder* obsoleteFieldsOf( PdmObjectHandle* object )
{
    if ( !object || !object->obsoleteStorage() ) return nullptr;

    for ( auto& holder : object->obsoleteStorage()->holders )
    {
        if ( auto* typedHolder = dynamic_cast<Holder*>( holder.get() ) ) return typedHolder;
    }

    return nullptr;
}

//==================================================================================================
/// Maps owner class keywords to the holders of obsolete fields, and runs the migration of the obsolete fields
//==================================================================================================
class PdmObsoleteFieldRegistry
{
public:
    using HolderFactory = std::function<std::unique_ptr<PdmObsoleteFieldsBase>( PdmObjectHandle& owner )>;

    struct Entry
    {
        QString       ownerClassKeyword;
        QString       holderName;
        QString       obsoleteIn;
        HolderFactory factory;
    };

    static PdmObsoleteFieldRegistry* instance();

    template <typename Owner, typename Holder>
    bool registerHolder( const QString& obsoleteIn )
    {
        auto factory = []( PdmObjectHandle& owner ) -> std::unique_ptr<PdmObsoleteFieldsBase>
        {
            auto* typedOwner = dynamic_cast<Owner*>( &owner );
            if ( !typedOwner ) return nullptr;
            return std::make_unique<Holder>( *typedOwner );
        };

        addEntry( { Owner::classKeywordStatic(), QString( typeid( Holder ).name() ), obsoleteIn, factory } );
        return true;
    }

    std::vector<Entry> entries() const;

    /// Returns the obsolete field matching the keyword, and creates the holders for the object when needed.
    /// Returns nullptr if the keyword is not an obsolete keyword of the object.
    PdmFieldHandle* findOrCreateObsoleteField( PdmObjectHandle* object, const QString& keyword );

    /// The obsolete keywords of the object, including aliases. Creates the holders of the object, and
    /// destroys them again if they did not exist before.
    std::vector<QString> obsoleteKeywords( PdmObjectHandle* object );

    /// Checks all the registered holders. Creates every class in the factory to check the keywords. Returns a
    /// description of each problem: an owner class that is not in the factory, an obsolete keyword that is the same
    /// as the keyword or alias of a live field or of another obsolete field, and an obsoleteIn that is neither
    /// "YYYY.MM" nor "unknown".
    std::vector<QString> validate( PdmObjectFactory* factory );

    /// Moves child objects from the holders into the live object tree. Call after reading an object.
    static void restructure( PdmObjectHandle* root );

    /// Moves the values from the holders into the current model, and deletes the holders. Call after the references
    /// are resolved, and before initAfterRead().
    static void propagate( PdmObjectHandle* root );

private:
    PdmObsoleteFieldRegistry() = default;

    void addEntry( Entry entry );

    std::vector<Entry> entriesForObject( const PdmObjectHandle* object ) const;
    void               createHolders( PdmObjectHandle* object, const std::vector<Entry>& entries ) const;

private:
    mutable std::mutex m_mutex;
    std::vector<Entry> m_entries;

    // The obsolete keywords of each owner class, filled on the first lookup of the class
    std::map<QString, std::vector<QString>> m_keywordsByOwnerClass;
};

namespace PdmObsolete
{
    template <typename FieldType>
    void initField( PdmObjectHandle& owner, FieldType* field, const QString& keyword )
    {
        addXmlCapabilityToField( field );
        owner.addObsoleteField( field, keyword );
        registerClassWithField( xmlObj( &owner )->classKeyword(), field );
        field->xmlCapability()->setIOWritable( false );
    }

    template <typename T>
    void initFieldWithDefault( PdmObjectHandle&               owner,
                               PdmField<T>*                   field,
                               const QString&                 keyword,
                               const std::type_identity_t<T>& defaultValue )
    {
        initField( owner, field, keyword );
        field->setDefaultValue( defaultValue );
        *field = defaultValue;
    }

    template <typename E>
    void initFieldWithDefault( PdmObjectHandle&               owner,
                               PdmField<AppEnum<E>>*          field,
                               const QString&                 keyword,
                               const std::type_identity_t<E>& defaultValue )
    {
        initField( owner, field, keyword );
        field->setDefaultValue( AppEnum<E>( defaultValue ) );
        *field = AppEnum<E>( defaultValue );
    }
} // namespace PdmObsolete

} // namespace caf

/// Initializes a field in a holder derived from caf::PdmObsoleteFields. The owner is the owner object of the holder.
#define CAF_PDM_InitObsoleteField( owner, field, keyword, default )               \
    {                                                                             \
        CAF_PDM_VERIFY_XML_KEYWORD( keyword )                                     \
        caf::PdmObsolete::initFieldWithDefault( owner, field, keyword, default ); \
    }

#define CAF_PDM_InitObsoleteFieldNoDefault( owner, field, keyword ) \
    {                                                               \
        CAF_PDM_VERIFY_XML_KEYWORD( keyword )                       \
        caf::PdmObsolete::initField( owner, field, keyword );       \
    }

/// Registers a holder class for an owner class. Place in the cpp file of the holder, at namespace scope.
/// obsoleteIn is the main release ("YYYY.MM") where the fields became obsolete, or "unknown".
#define CAF_PDM_REGISTER_OBSOLETE_FIELDS( Owner, Holder, obsoleteIn )                 \
    static bool PDM_OBJECT_STRING_CONCATENATE( registerObsolete##Holder, __LINE__ ) = \
        caf::PdmObsoleteFieldRegistry::instance() -> registerHolder<Owner, Holder>( obsoleteIn )
