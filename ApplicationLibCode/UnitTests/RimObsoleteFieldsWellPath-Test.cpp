#include "gtest/gtest.h"

#include "RimCompletionEnums.h"
#include "RimFileWellPath.h"
#include "RimObsoleteFieldsTestTools.h"
#include "RimProject.h"
#include "RimSegmentCollection.h"
#include "RimWellPathCompletionSettings.h"
#include "RimWellPathCompletions.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

using namespace RimObsoleteTestTools;

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellPathTest, CompletionSettingsTextReferenceDepthBecomesNumeric )
{
    ScopedProjectFileVersion version( "2025.01.0" );

    auto settings = readLegacyObject<RimWellPathCompletionSettings>(
        "<WellPathCompletionSettings><ReferenceDepthForExport>1234.5</ReferenceDepthForExport></WellPathCompletionSettings>" );

    ASSERT_TRUE( settings->referenceDepth().has_value() );
    EXPECT_DOUBLE_EQ( 1234.5, settings->referenceDepth().value() );
    EXPECT_FALSE( settings->drainageRadius().has_value() );

    // The obsolete fields are never written back
    EXPECT_FALSE( settings->xmlCapability()->writeObjectToXmlString().contains( "ReferenceDepthForExport" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellPathTest, CompletionSettingsTextReferenceDepthIgnoredForNewerFiles )
{
    ScopedProjectFileVersion version( "2026.01.0" );

    auto settings = readLegacyObject<RimWellPathCompletionSettings>(
        "<WellPathCompletionSettings><ReferenceDepthForExport>1234.5</ReferenceDepthForExport></WellPathCompletionSettings>" );

    EXPECT_FALSE( settings->referenceDepth().has_value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellPathTest, CompletionsExportSettingsMovedToCompletionSettings )
{
    ScopedProjectFileVersion version( "2020.10.1.2" );

    auto wellPath = readLegacyObject<RimFileWellPath>(
        "<WellPath><Completions><WellPathCompletions><WellNameForExport>OLD-NAME</WellNameForExport><AllowWellCrossFlow>false</"
        "AllowWellCrossFlow></WellPathCompletions></Completions></WellPath>" );

    ASSERT_TRUE( wellPath->completionSettings() != nullptr );
    EXPECT_EQ( QString( "OLD-NAME" ), wellPath->completionSettings()->wellNameForExport() );
    EXPECT_FALSE( wellPath->completionSettings()->allowWellCrossFlow() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellPathTest, CompletionSettingsPressureDropAppliedToSegmentCollection )
{
    ScopedProjectFileVersion version( "2025.10.0" );

    auto wellPath = readLegacyObject<RimFileWellPath>(
        "<WellPath><CompletionSettings><WellPathCompletionSettings><PressureDrop>H--</PressureDrop><LengthAndDepth>INC</LengthAndDepth>"
        "</WellPathCompletionSettings></CompletionSettings></WellPath>" );

    ASSERT_TRUE( wellPath->completions() != nullptr );
    auto* segments = wellPath->completions()->segmentCollection();
    ASSERT_TRUE( segments != nullptr );
    EXPECT_EQ( RimCompletionEnums::PressureDropType::HYDROSTATIC, segments->pressureDrop().value() );
    EXPECT_EQ( RimCompletionEnums::LengthAndDepthType::INC, segments->lengthAndDepth().value() );
}
