#include "cafPdmObsoleteFields.h"

#include "cafPdmFieldHandle.h"
#include "cafPdmLogging.h"
#include "cafPdmPointer.h"
#include "cafPdmXmlFieldHandle.h"

#include <QRegularExpression>
#include <algorithm>
#include <exception>
#include <set>

namespace caf
{
//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static std::vector<PdmObjectHandle*> liveChildren( PdmObjectHandle* object )
{
    std::vector<PdmObjectHandle*> children;
    for ( auto field : object->fields() )
    {
        if ( !field ) continue;

        auto fieldChildren = field->children();
        children.insert( children.end(), fieldChildren.begin(), fieldChildren.end() );
    }

    return children;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static QString classKeywordOf( PdmObjectHandle* object )
{
    auto xml = object->xmlCapability();
    return xml ? xml->classKeyword() : QString( "unknown class" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static QString obsoleteFieldKeywords( const PdmObsoleteStorage* storage )
{
    QString keywords;
    for ( auto field : storage->fields )
    {
        if ( storage->presentFields.count( field ) > 0 ) keywords += field->keyword() + " ";
    }

    return keywords.trimmed();
}

//--------------------------------------------------------------------------------------------------
/// Objects left in holders are never propagated. Mark them to avoid a warning when they are deleted.
//--------------------------------------------------------------------------------------------------
static void markAsPropagated( PdmObjectHandle* object )
{
    if ( auto* storage = object->obsoleteStorage() )
    {
        storage->isPropagated = true;
        for ( auto field : storage->fields )
        {
            for ( auto child : field->children() )
            {
                markAsPropagated( child );
            }
        }
    }

    for ( auto child : liveChildren( object ) )
    {
        markAsPropagated( child );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static void markHeldObjectsAsPropagated( PdmObjectHandle* object )
{
    auto* storage         = object->obsoleteStorage();
    storage->isPropagated = true;
    for ( auto field : storage->fields )
    {
        for ( auto child : field->children() )
        {
            markAsPropagated( child );
        }
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmObsoleteFieldRegistry* PdmObsoleteFieldRegistry::instance()
{
    static PdmObsoleteFieldRegistry registry;
    return &registry;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmObsoleteFieldRegistry::addEntry( Entry entry )
{
    std::lock_guard<std::mutex> lock( m_mutex );
    m_entries.push_back( std::move( entry ) );
    m_keywordsByOwnerClass.clear();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<PdmObsoleteFieldRegistry::Entry> PdmObsoleteFieldRegistry::entries() const
{
    std::lock_guard<std::mutex> lock( m_mutex );
    return m_entries;
}

//--------------------------------------------------------------------------------------------------
/// The entries of the object, ordered with the holders of the most basic classes first.
//--------------------------------------------------------------------------------------------------
std::vector<PdmObsoleteFieldRegistry::Entry> PdmObsoleteFieldRegistry::entriesForObject( const PdmObjectHandle* object ) const
{
    auto xml = object->xmlCapability();
    if ( !xml ) return {};

    std::lock_guard<std::mutex> lock( m_mutex );

    std::vector<Entry> result;
    std::set<QString>  visitedClasses;
    for ( const QString& classKeyword : xml->classInheritanceStack() )
    {
        // A class without its own keyword repeats the keyword of its base class in the stack
        if ( !visitedClasses.insert( classKeyword ).second ) continue;

        for ( const Entry& entry : m_entries )
        {
            if ( entry.ownerClassKeyword == classKeyword ) result.push_back( entry );
        }
    }

    return result;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmObsoleteFieldRegistry::createHolders( PdmObjectHandle* object, const std::vector<Entry>& entries ) const
{
    for ( const Entry& entry : entries )
    {
        auto holder = entry.factory( *object );
        if ( holder ) object->ensureObsoleteStorage().holders.push_back( std::move( holder ) );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static std::vector<QString> keywordsOfFields( const PdmObsoleteStorage& storage )
{
    std::vector<QString> keywords;
    for ( auto field : storage.fields )
    {
        keywords.push_back( field->keyword() );
        for ( const QString& alias : field->keywordAliases() )
        {
            keywords.push_back( alias );
        }
    }

    return keywords;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmFieldHandle* PdmObsoleteFieldRegistry::findOrCreateObsoleteField( PdmObjectHandle* object, const QString& keyword )
{
    if ( !object || !object->xmlCapability() ) return nullptr;

    if ( auto field = object->findObsoleteField( keyword ) ) return field;

    // The holders are already created, and none of them has the keyword
    if ( object->obsoleteStorage() && !object->obsoleteStorage()->holders.empty() ) return nullptr;

    const QString ownerClass = object->xmlCapability()->classKeyword();
    {
        std::lock_guard<std::mutex> lock( m_mutex );
        auto                        it = m_keywordsByOwnerClass.find( ownerClass );
        if ( it != m_keywordsByOwnerClass.end() &&
             std::find( it->second.begin(), it->second.end(), keyword ) == it->second.end() )
        {
            return nullptr;
        }
    }

    auto classEntries = entriesForObject( object );
    if ( classEntries.empty() )
    {
        std::lock_guard<std::mutex> lock( m_mutex );
        m_keywordsByOwnerClass[ownerClass] = {};
        return nullptr;
    }

    createHolders( object, classEntries );

    if ( auto* storage = object->obsoleteStorage() )
    {
        std::lock_guard<std::mutex> lock( m_mutex );
        m_keywordsByOwnerClass[ownerClass] = keywordsOfFields( *storage );
    }

    auto field = object->findObsoleteField( keyword );
    if ( !field && object->obsoleteStorage() )
    {
        object->obsoleteStorage()->isPropagated = true;
        object->destroyObsoleteStorage();
    }

    return field;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<QString> PdmObsoleteFieldRegistry::obsoleteKeywords( PdmObjectHandle* object )
{
    if ( !object ) return {};

    if ( object->obsoleteStorage() ) return keywordsOfFields( *object->obsoleteStorage() );

    createHolders( object, entriesForObject( object ) );

    std::vector<QString> keywords;
    if ( auto* storage = object->obsoleteStorage() )
    {
        keywords              = keywordsOfFields( *storage );
        storage->isPropagated = true;
        object->destroyObsoleteStorage();
    }

    return keywords;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<QString> PdmObsoleteFieldRegistry::validate( PdmObjectFactory* factory )
{
    std::vector<QString> errors;

    const QRegularExpression versionPattern( "^\\d{4}\\.\\d{2}$" );

    const std::vector<QString> factoryKeywords = factory->classKeywords();
    for ( const Entry& entry : entries() )
    {
        if ( entry.obsoleteIn != "unknown" && !versionPattern.match( entry.obsoleteIn ).hasMatch() )
        {
            errors.push_back( QString( "%1 : obsoleteIn '%2' is neither YYYY.MM nor 'unknown'" )
                                  .arg( entry.holderName )
                                  .arg( entry.obsoleteIn ) );
        }
    }

    // Abstract owner classes are not in the factory, but they are base classes of classes in the factory
    std::set<QString> knownClassKeywords( factoryKeywords.begin(), factoryKeywords.end() );
    for ( const QString& classKeyword : factoryKeywords )
    {
        std::unique_ptr<PdmObjectHandle> object( factory->create( classKeyword ) );
        if ( !object || !object->xmlCapability() ) continue;

        for ( const QString& keyword : object->xmlCapability()->classInheritanceStack() )
        {
            knownClassKeywords.insert( keyword );
        }
    }

    for ( const Entry& entry : entries() )
    {
        if ( knownClassKeywords.count( entry.ownerClassKeyword ) == 0 )
        {
            errors.push_back( QString( "%1 : owner class %2 is not in the object factory" )
                                  .arg( entry.holderName )
                                  .arg( entry.ownerClassKeyword ) );
        }
    }

    for ( const QString& classKeyword : factoryKeywords )
    {
        std::unique_ptr<PdmObjectHandle> object( factory->create( classKeyword ) );
        if ( !object || !object->xmlCapability() ) continue;

        const std::vector<QString> obsoleteKeywordsOfObject = obsoleteKeywords( object.get() );

        std::set<QString> liveKeywords;
        for ( auto field : object->fields() )
        {
            liveKeywords.insert( field->keyword() );
            for ( const QString& alias : field->keywordAliases() )
            {
                liveKeywords.insert( alias );
            }
        }

        std::set<QString> seenKeywords;
        for ( const QString& keyword : obsoleteKeywordsOfObject )
        {
            if ( liveKeywords.count( keyword ) > 0 )
            {
                errors.push_back(
                    QString( "%1 : obsolete keyword %2 is also the keyword of a live field" ).arg( classKeyword ).arg( keyword ) );
            }

            if ( !seenKeywords.insert( keyword ).second )
            {
                errors.push_back( QString( "%1 : obsolete keyword %2 is used by more than one obsolete field" )
                                      .arg( classKeyword )
                                      .arg( keyword ) );
            }
        }
    }

    return errors;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmObsoleteFieldRegistry::restructure( PdmObjectHandle* root )
{
    if ( !root || PdmObsoleteFieldsBase::liveHolderCount() == 0 ) return;

    if ( auto* storage = root->obsoleteStorage() )
    {
        for ( auto& holder : storage->holders )
        {
            try
            {
                holder->restructureOwner();
            }
            catch ( const std::exception& e )
            {
                CAF_PDM_LOG_ERROR( QString( "Failed to restructure obsolete fields of %1 (%2) : %3" )
                                       .arg( classKeywordOf( root ) )
                                       .arg( obsoleteFieldKeywords( storage ) )
                                       .arg( e.what() ) );
            }
        }
    }

    // Children moved into the live tree by the holders are visited, as the children are collected after the holders
    for ( auto child : liveChildren( root ) )
    {
        restructure( child );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static void collectObjectsWithObsoleteFields( PdmObjectHandle* object, std::vector<PdmPointer<PdmObjectHandle>>& objects )
{
    for ( auto child : liveChildren( object ) )
    {
        collectObjectsWithObsoleteFields( child, objects );
    }

    if ( object->obsoleteStorage() ) objects.push_back( object );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmObsoleteFieldRegistry::propagate( PdmObjectHandle* root )
{
    if ( !root || PdmObsoleteFieldsBase::liveHolderCount() == 0 ) return;

    std::vector<PdmPointer<PdmObjectHandle>> objects;
    collectObjectsWithObsoleteFields( root, objects );
    if ( objects.empty() ) return;

    PdmReadContext context;
    {
        PdmObjectHandle* top = root;
        while ( top->parentField() && top->parentField()->ownerObject() )
        {
            top = top->parentField()->ownerObject();
        }
        if ( auto xml = top->xmlCapability() ) context.fileVersion = xml->fileVersion();
    }

    for ( auto& object : objects )
    {
        if ( object.isNull() || !object->obsoleteStorage() ) continue;

        auto* storage = object->obsoleteStorage();
        for ( auto& holder : storage->holders )
        {
            try
            {
                holder->propagateOwner( context );
            }
            catch ( const std::exception& e )
            {
                CAF_PDM_LOG_ERROR( QString( "Failed to propagate obsolete fields of %1 (%2) : %3" )
                                       .arg( classKeywordOf( object.rawPtr() ) )
                                       .arg( obsoleteFieldKeywords( storage ) )
                                       .arg( e.what() ) );
            }
        }
    }

    // All holders are kept until every object is done, as an object can read the holder of another object
    for ( auto& object : objects )
    {
        if ( object.isNull() ) continue;

        markHeldObjectsAsPropagated( object.rawPtr() );
        object->destroyObsoleteStorage();
    }
}

} // namespace caf
