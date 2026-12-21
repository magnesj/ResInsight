#include "gtest/gtest.h"

#include "cafAppEnum.h"
#include "cafPdmChildArrayField.h"
#include "cafPdmChildField.h"
#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObject.h"
#include "cafPdmObsoleteFields.h"
#include "cafPdmPtrField.h"

#include <QString>

namespace obsolete_test
{
class Item : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    Item()
    {
        CAF_PDM_InitObject( "Item" );
        CAF_PDM_InitField( &m_value, "Value", 0.0, "Value" );
    }

    caf::PdmField<double> m_value;
};
CAF_PDM_SOURCE_INIT( Item, "ObsoleteTestItem" );

class Base : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    enum Mode
    {
        MODE_A,
        MODE_B
    };

    Base()
    {
        CAF_PDM_InitObject( "Base" );
        CAF_PDM_InitField( &m_baseValue, "BaseValue", 0, "BaseValue" );
        CAF_PDM_InitField( &m_size, "Size", 1.0, "Size" );
        CAF_PDM_InitField( &m_label, "Label", QString(), "Label" );
        CAF_PDM_InitField( &m_mode, "Mode", caf::AppEnum<Mode>( MODE_A ), "Mode" );
        CAF_PDM_InitFieldNoDefault( &m_child, "Child", "Child" );
        CAF_PDM_InitFieldNoDefault( &m_items, "Items", "Items" );
        CAF_PDM_InitFieldNoDefault( &m_current, "Current", "Current" );
    }

    caf::PdmField<int>                m_baseValue;
    caf::PdmField<double>             m_size;
    caf::PdmField<QString>            m_label;
    caf::PdmField<caf::AppEnum<Mode>> m_mode;
    caf::PdmChildField<Item*>         m_child;
    caf::PdmChildArrayField<Item*>    m_items;
    caf::PdmPtrField<Item*>           m_current;
};
CAF_PDM_SOURCE_INIT( Base, "ObsoleteTestBase" );

class Derived : public Base
{
    CAF_PDM_HEADER_INIT;

public:
    Derived()
    {
        CAF_PDM_InitObject( "Derived" );
        CAF_PDM_InitField( &m_derivedValue, "DerivedValue", 0, "DerivedValue" );
    }

    caf::PdmField<int> m_derivedValue;
};
CAF_PDM_SOURCE_INIT( Derived, "ObsoleteTestDerived" );
} // namespace obsolete_test

namespace caf
{
template <>
void AppEnum<obsolete_test::Base::Mode>::setUp()
{
    addItem( obsolete_test::Base::MODE_A, "MODE_A", "A" );
    addItem( obsolete_test::Base::MODE_B, "MODE_B", "B" );
    setDefault( obsolete_test::Base::MODE_A );
}
} // namespace caf

namespace obsolete_test
{
class Base_obsolete : public caf::PdmObsoleteFields<Base>
{
public:
    explicit Base_obsolete( Base& owner )
        : caf::PdmObsoleteFields<Base>( owner )
    {
        CAF_PDM_InitObsoleteField( owner, &m_oldSize, "OldSize", 0.0 );
        CAF_PDM_InitObsoleteField( owner, &m_oldMode, "OldMode", caf::AppEnum<Base::Mode>( Base::MODE_A ) );
        CAF_PDM_InitObsoleteField( owner, &m_oldLabelNumber, "OldLabelNumber", 0 );
        CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_oldChild, "OldChild" );
        CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_oldItems, "OldItems" );
        CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_oldCurrent, "OldCurrent" );
    }

    caf::PdmField<double>                   m_oldSize;
    caf::PdmField<caf::AppEnum<Base::Mode>> m_oldMode;
    caf::PdmField<int>                      m_oldLabelNumber;
    caf::PdmChildField<Item*>               m_oldChild;
    caf::PdmChildArrayField<Item*>          m_oldItems;
    caf::PdmPtrField<Item*>                 m_oldCurrent;

    static int     propagateCount;
    static bool    lastWasPresent;
    static QString lastFileVersion;

protected:
    void restructure( Base& owner ) override
    {
        takeChild( m_oldChild, owner.m_child );
        takeChild( m_oldItems, owner.m_items );
    }

    void propagate( Base& owner, const caf::PdmReadContext& context ) override
    {
        propagateCount++;
        lastFileVersion = context.fileVersion;
        lastWasPresent  = isPresent( m_oldSize );

        if ( isPresent( m_oldSize ) ) moveTo( m_oldSize, owner.m_size );
        if ( isPresent( m_oldMode ) ) moveTo( m_oldMode, owner.m_mode );
        if ( isPresent( m_oldLabelNumber ) )
            convert( m_oldLabelNumber, owner.m_label, []( int number ) { return QString( "label%1" ).arg( number ); } );
        if ( isPresent( m_oldCurrent ) ) moveTo( m_oldCurrent, owner.m_current );
    }
};
int     Base_obsolete::propagateCount = 0;
bool    Base_obsolete::lastWasPresent = false;
QString Base_obsolete::lastFileVersion;

CAF_PDM_REGISTER_OBSOLETE_FIELDS( Base, Base_obsolete, "2026.11" );

class Derived_obsolete : public caf::PdmObsoleteFields<Derived>
{
public:
    explicit Derived_obsolete( Derived& owner )
        : caf::PdmObsoleteFields<Derived>( owner )
    {
        CAF_PDM_InitObsoleteField( owner, &m_oldDerived, "OldDerived", 0 );
    }

    caf::PdmField<int> m_oldDerived;

protected:
    void propagate( Derived& owner, const caf::PdmReadContext& ) override
    {
        moveTo( m_oldDerived, owner.m_derivedValue );
    }
};

CAF_PDM_REGISTER_OBSOLETE_FIELDS( Derived, Derived_obsolete, "2026.11" );

template <typename T>
std::unique_ptr<T> readObject( const QString& xml )
{
    auto object = std::make_unique<T>();
    object->xmlCapability()->readObjectFromXmlString( xml, caf::PdmDefaultObjectFactory::instance() );
    object->xmlCapability()->initAfterReadRecursively();
    return object;
}
} // namespace obsolete_test

using namespace obsolete_test;

TEST( PdmObsoleteFields, ScalarEnumAndConvert )
{
    Base_obsolete::propagateCount = 0;

    auto object = readObject<Base>( "<ObsoleteTestBase><OldSize>5.5</OldSize><OldMode>MODE_B</OldMode>"
                                    "<OldLabelNumber>7</OldLabelNumber><BaseValue>3</BaseValue></ObsoleteTestBase>" );

    EXPECT_DOUBLE_EQ( 5.5, object->m_size() );
    EXPECT_EQ( Base::MODE_B, object->m_mode() );
    EXPECT_EQ( QString( "label7" ), object->m_label() );
    EXPECT_EQ( 3, object->m_baseValue() );
    EXPECT_EQ( 1, Base_obsolete::propagateCount );

    EXPECT_EQ( nullptr, object->obsoleteStorage() );
    EXPECT_EQ( 0, caf::PdmObsoleteFieldsBase::liveHolderCount() );
}

TEST( PdmObsoleteFields, KeywordAbsentLeavesLiveValue )
{
    auto object = readObject<Base>( "<ObsoleteTestBase><Size>2.5</Size></ObsoleteTestBase>" );

    EXPECT_DOUBLE_EQ( 2.5, object->m_size() );
    EXPECT_EQ( nullptr, object->obsoleteStorage() );
}

TEST( PdmObsoleteFields, OnlyLiveFieldsReadWhenNoObsoleteKeywords )
{
    Base_obsolete::propagateCount = 0;

    auto object = readObject<Base>( "<ObsoleteTestBase><Size>2.5</Size></ObsoleteTestBase>" );
    EXPECT_EQ( 0, Base_obsolete::propagateCount );
}

TEST( PdmObsoleteFields, ObsoleteFieldIsNotAPartOfTheObject )
{
    auto object = readObject<Base>( "<ObsoleteTestBase><OldSize>5.5</OldSize></ObsoleteTestBase>" );

    for ( auto field : object->fields() )
    {
        EXPECT_NE( QString( "OldSize" ), field->keyword() );
    }

    const QString xml = object->xmlCapability()->writeObjectToXmlString();
    EXPECT_FALSE( xml.contains( "OldSize" ) );
    EXPECT_TRUE( xml.contains( "<Size>5.5</Size>" ) );
}

TEST( PdmObsoleteFields, InheritedHolderAndDerivedHolder )
{
    auto object = readObject<Derived>(
        "<ObsoleteTestDerived><OldSize>4</OldSize><OldDerived>9</OldDerived></ObsoleteTestDerived>" );

    EXPECT_DOUBLE_EQ( 4.0, object->m_size() );
    EXPECT_EQ( 9, object->m_derivedValue() );
    EXPECT_EQ( 0, caf::PdmObsoleteFieldsBase::liveHolderCount() );
}

TEST( PdmObsoleteFields, ObjectDestroyedWithPendingHolder )
{
    {
        Base object;
        auto field = caf::PdmObsoleteFieldRegistry::instance()->findOrCreateObsoleteField( &object, "OldSize" );
        ASSERT_NE( nullptr, field );
        EXPECT_NE( nullptr, object.obsoleteStorage() );
        EXPECT_GT( caf::PdmObsoleteFieldsBase::liveHolderCount(), 0 );
    }

    EXPECT_EQ( 0, caf::PdmObsoleteFieldsBase::liveHolderCount() );
}

TEST( PdmObsoleteFields, ChildAndChildArrayAreMovedToLiveFields )
{
    auto object = readObject<Base>( "<ObsoleteTestBase>"
                                    "<OldChild><ObsoleteTestItem><Value>1.5</Value></ObsoleteTestItem></OldChild>"
                                    "<OldItems><ObsoleteTestItem><Value>2</Value></ObsoleteTestItem>"
                                    "<ObsoleteTestItem><Value>3</Value></ObsoleteTestItem></OldItems>"
                                    "</ObsoleteTestBase>" );

    ASSERT_NE( nullptr, object->m_child() );
    EXPECT_DOUBLE_EQ( 1.5, object->m_child()->m_value() );
    EXPECT_EQ( object.get(), object->m_child()->parentField()->ownerObject() );

    ASSERT_EQ( 2u, object->m_items.size() );
    EXPECT_DOUBLE_EQ( 3.0, object->m_items[1]->m_value() );
}

TEST( PdmObsoleteFields, PointerResolvedWithRelativeReference )
{
    Base  source;
    auto* item1 = new Item;
    auto* item2 = new Item;
    source.m_items.push_back( item1 );
    source.m_items.push_back( item2 );
    source.m_current = item2;

    QString xml = source.xmlCapability()->writeObjectToXmlString();
    ASSERT_TRUE( xml.contains( "<Current>" ) );
    xml.replace( "<Current>", "<OldCurrent>" ).replace( "</Current>", "</OldCurrent>" );

    Base target;
    target.xmlCapability()->readObjectFromXmlString( xml, caf::PdmDefaultObjectFactory::instance() );
    target.xmlCapability()->resolveReferencesRecursively();
    target.xmlCapability()->initAfterReadRecursively();

    ASSERT_EQ( 2u, target.m_items.size() );
    EXPECT_EQ( target.m_items[1], target.m_current() );
}

TEST( PdmObsoleteFields, RegistryIsConsistent )
{
    const auto errors = caf::PdmObsoleteFieldRegistry::instance()->validate( caf::PdmDefaultObjectFactory::instance() );
    for ( const auto& error : errors )
    {
        ADD_FAILURE() << error.toStdString();
    }
}
