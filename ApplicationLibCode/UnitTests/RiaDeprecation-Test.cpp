#include "gtest/gtest.h"

#include "RiaDeprecation.h"
#include "RiaObsoleteFieldMacros.h"

#include "cafPdmField.h"
#include "cafPdmObject.h"

#include <set>

namespace
{
const char* validRegistry = R"(
[[deprecation]]
id = "feature-a"
title = "Feature A"
replacement = "Use B."
deprecated_in = "2026.09"
remove_in = "2027.01"
issue = 123

[[deprecation]]
id = "feature-b"
title = "Feature B"
deprecated_in = "2026.11"
notify_clients = false
)";
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, ParseRegistry )
{
    QString error;
    auto    entries = RiaDeprecation::parseRegistry( validRegistry, &error );

    ASSERT_TRUE( error.isEmpty() ) << error.toStdString();
    ASSERT_EQ( 2u, entries.size() );

    EXPECT_EQ( "feature-a", entries[0].id.toStdString() );
    EXPECT_EQ( "Use B.", entries[0].replacement.toStdString() );
    EXPECT_EQ( 123, entries[0].issue );
    EXPECT_TRUE( entries[0].notifyClients );
    ASSERT_TRUE( entries[0].removeIn.has_value() );
    EXPECT_EQ( "2027.01", entries[0].removeIn->toString().toStdString() );

    EXPECT_FALSE( entries[1].removeIn.has_value() );
    EXPECT_FALSE( entries[1].notifyClients );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, ParseRegistryReportsErrors )
{
    QString error;

    EXPECT_TRUE( RiaDeprecation::parseRegistry( "[[deprecation]]\nid = \"a\"\ntitle = \"A\"\ndeprecated_in = \"soon\"\n", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    error.clear();
    EXPECT_TRUE( RiaDeprecation::parseRegistry( "[[deprecation]]\ntitle = \"A\"\ndeprecated_in = \"2026.11\"\n", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    error.clear();
    EXPECT_TRUE( RiaDeprecation::parseRegistry( "this is not toml", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    const QString header = "[[deprecation]]\nid = \"a\"\ntitle = \"A\"\ndeprecated_in = \"2026.11\"\n";

    error.clear();
    EXPECT_TRUE( RiaDeprecation::parseRegistry( "[deprecation]\nid = \"a\"\n", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    error.clear();
    EXPECT_TRUE( RiaDeprecation::parseRegistry( header + "notify_clients = \"false\"\n", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    error.clear();
    EXPECT_TRUE(
        RiaDeprecation::parseRegistry( "[[deprecation]]\nid = \"a\"\ntitle = \"A\\u2019s\"\ndeprecated_in = \"2026.11\"\n", &error ).empty() );
    EXPECT_FALSE( error.isEmpty() );

    error.clear();
    EXPECT_EQ( 1u,
               RiaDeprecation::parseRegistry( "[[deprecation]]\nid = \"a\"\ntitle = \"A\\u2019s\"\ndeprecated_in = "
                                              "\"2026.11\"\nnotify_clients = false\n",
                                              &error )
                   .size() );
    EXPECT_TRUE( error.isEmpty() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, MessageAndRemovalDeadline )
{
    auto entries = RiaDeprecation::parseRegistry( validRegistry );
    ASSERT_EQ( 2u, entries.size() );

    EXPECT_EQ( "Feature A is deprecated since 2026.09 and will be removed in 2027.01. Use B.", entries[0].message().toStdString() );
    EXPECT_EQ( "Feature B is deprecated since 2026.11.", entries[1].message().toStdString() );

    EXPECT_FALSE( entries[0].isPastRemoval( { 2026, 11 } ) );
    EXPECT_TRUE( entries[0].isPastRemoval( { 2027, 1 } ) );
    EXPECT_TRUE( entries[0].isPastRemoval( { 2027, 2 } ) );
    EXPECT_FALSE( entries[1].isPastRemoval( { 2099, 1 } ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, CollectOnlyEntriesNotifyingClients )
{
    RiaDeprecation::setRegistryForTesting( RiaDeprecation::parseRegistry( validRegistry ) );

    RiaDeprecation::beginCollect();
    RiaDeprecation::warn( "feature-a" );
    RiaDeprecation::warn( "feature-a" );
    RiaDeprecation::warn( "feature-b" );
    auto collected = RiaDeprecation::endCollect();

    EXPECT_EQ( 2u, collected.size() );

    RiaDeprecation::resetSessionStateForTesting();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, InteractiveNotificationOncePerSession )
{
    RiaDeprecation::setRegistryForTesting( RiaDeprecation::parseRegistry( validRegistry ) );

    int notifications = 0;
    RiaDeprecation::setInteractiveNotifier( [&notifications]( const QString&, const QString& ) { notifications++; } );

    RiaDeprecation::warn( "feature-a" );
    EXPECT_EQ( 0, notifications );

    RiaDeprecation::warnInteractive( "feature-a" );
    RiaDeprecation::warnInteractive( "feature-a" );
    EXPECT_EQ( 1, notifications );

    RiaDeprecation::warnInteractive( "feature-b" );
    EXPECT_EQ( 2, notifications );

    RiaDeprecation::resetSessionStateForTesting();
}

//--------------------------------------------------------------------------------------------------
/// The embedded registry must be valid. This fails when a deprecated feature has passed its removal
/// version: remove the feature code and the registry entry (see docs/agents/deprecation.md).
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, EmbeddedRegistryIsValidAndNothingIsPastRemoval )
{
    const auto& entries = RiaDeprecation::entries();
    ASSERT_FALSE( entries.empty() );

    const auto currentVersion = RiaDeprecation::currentVersion();

    std::set<QString> ids;
    for ( const auto& entry : entries )
    {
        EXPECT_TRUE( ids.insert( entry.id ).second ) << "Duplicate deprecation id " << entry.id.toStdString();
        EXPECT_FALSE( entry.isPastRemoval( currentVersion ) )
            << entry.id.toStdString() << " is past its removal version " << entry.removeIn->toString().toStdString();
        if ( entry.removeIn ) EXPECT_LT( entry.deprecatedIn, *entry.removeIn ) << entry.id.toStdString();
    }
}

class ObsoleteFieldTestObject : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    ObsoleteFieldTestObject()
    {
        CAF_PDM_InitObject( "ObsoleteFieldTestObject" );

        CAF_PDM_InitObsoleteField( &m_field_OBSOLETE, "Field", 1.0, "2026.11" );
        CAF_PDM_InitObsoleteFieldNoDefault( &m_fieldNoDefault_OBSOLETE, "FieldNoDefault", "2026.11" );
        CAF_PDM_InitObsoleteScriptableField( &m_scriptable_OBSOLETE, "Scriptable", 1.0, "2026.11" );
        CAF_PDM_InitObsoleteScriptableFieldNoDefault( &m_scriptableNoDefault_OBSOLETE, "ScriptableNoDefault", "2026.11" );
        CAF_PDM_InitObsoleteScriptableFieldWithScriptKeyword( &m_withKeyword_OBSOLETE, "withKeyword", "WithKeyword", 1.0, "2026.11" );
        CAF_PDM_InitObsoleteScriptableFieldWithScriptKeywordNoDefault( &m_withKeywordNoDefault_OBSOLETE,
                                                                       "withKeywordNoDefault",
                                                                       "WithKeywordNoDefault",
                                                                       "2026.11" );
    }

    caf::PdmField<double> m_field_OBSOLETE;
    caf::PdmField<double> m_fieldNoDefault_OBSOLETE;
    caf::PdmField<double> m_scriptable_OBSOLETE;
    caf::PdmField<double> m_scriptableNoDefault_OBSOLETE;
    caf::PdmField<double> m_withKeyword_OBSOLETE;
    caf::PdmField<double> m_withKeywordNoDefault_OBSOLETE;
};

CAF_PDM_SOURCE_INIT( ObsoleteFieldTestObject, "ObsoleteFieldTestObject" );

//--------------------------------------------------------------------------------------------------
/// Obsolete fields are read from project files only. Scriptable variants stay scriptable.
//--------------------------------------------------------------------------------------------------
TEST( RiaDeprecationTest, ObsoleteFieldMacros )
{
    ObsoleteFieldTestObject object;

    for ( auto* field : object.fields() )
    {
        EXPECT_TRUE( field->xmlCapability()->isIOReadable() ) << field->keyword().toStdString();
        EXPECT_FALSE( field->xmlCapability()->isIOWritable() ) << field->keyword().toStdString();
        EXPECT_TRUE( field->uiCapability()->isUiHidden() ) << field->keyword().toStdString();
    }

    using Scripting = caf::PdmAbstractFieldScriptingCapability;
    EXPECT_EQ( nullptr, object.m_field_OBSOLETE.capability<Scripting>() );
    EXPECT_EQ( nullptr, object.m_fieldNoDefault_OBSOLETE.capability<Scripting>() );

    ASSERT_NE( nullptr, object.m_scriptable_OBSOLETE.capability<Scripting>() );
    ASSERT_NE( nullptr, object.m_scriptableNoDefault_OBSOLETE.capability<Scripting>() );
    ASSERT_NE( nullptr, object.m_withKeyword_OBSOLETE.capability<Scripting>() );
    ASSERT_NE( nullptr, object.m_withKeywordNoDefault_OBSOLETE.capability<Scripting>() );

    EXPECT_EQ( "Scriptable", object.m_scriptable_OBSOLETE.capability<Scripting>()->scriptFieldName().toStdString() );
    EXPECT_EQ( "WithKeyword", object.m_withKeyword_OBSOLETE.capability<Scripting>()->scriptFieldName().toStdString() );
}
