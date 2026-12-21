#include "gtest/gtest.h"

#include "RimObsoleteFieldsTestTools.h"
#include "RimProject.h"
#include "RimWellLogTrack.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

using namespace RimObsoleteTestTools;

namespace
{
const QString legacyTrackXml = "<WellLogPlotTrack>"
                               "<IsPropertyAxisEnabled>false</IsPropertyAxisEnabled>"
                               "<VisibleXRangeMin>5</VisibleXRangeMin>"
                               "<VisibleXRangeMax>50</VisibleXRangeMax>"
                               "<LogarithmicScaleX>true</LogarithmicScaleX>"
                               "<ShowXGridLines>GRID_X_NONE</ShowXGridLines>"
                               "<ExplicitTickIntervals>true</ExplicitTickIntervals>"
                               "<MajorTickIntervals>10</MajorTickIntervals>"
                               "<MinorTickIntervals>2</MinorTickIntervals>"
                               "<ColorShadingTransparency>20</ColorShadingTransparency>"
                               "<FormationSimulationWellName>W1</FormationSimulationWellName>"
                               "<ShowWellPathAttributes>true</ShowWellPathAttributes>"
                               "<OverburdenHeight>12</OverburdenHeight>"
                               "</WellLogPlotTrack>";
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellLogTrackTest, SettingsMovedToSettingsObjects )
{
    ScopedProjectFileVersion version( "2025.06.0" );

    auto track = readLegacyObject<RimWellLogTrack>( legacyTrackXml );

    const QString xml = track->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<IsEnabled>False </IsEnabled>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<VisibleRangeMin>5</VisibleRangeMin>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<VisibleRangeMax>50</VisibleRangeMax>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<IsLogarithmicScaleEnabled>True </IsLogarithmicScaleEnabled>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<GridVisibility>GRID_X_NONE</GridVisibility>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<MajorTickInterval>10</MajorTickInterval>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<MinorTickInterval>2</MinorTickInterval>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<ColorShadingTransparency>20</ColorShadingTransparency>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<FormationSimulationWellName>W1</FormationSimulationWellName>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<ShowWellPathAttributes>True </ShowWellPathAttributes>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<OverburdenHeight>12</OverburdenHeight>" ) ) << xml.toStdString();

    // The obsolete keywords are never written back
    EXPECT_FALSE( xml.contains( "<VisibleXRangeMin>" ) );
    EXPECT_FALSE( xml.contains( "<LogarithmicScaleX>" ) );
    EXPECT_FALSE( xml.contains( "<MajorTickIntervals>" ) );

    EXPECT_FALSE( track->isPropertyAxisEnabled() );
    EXPECT_TRUE( track->isLogarithmicScale() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsWellLogTrackTest, IgnoredForNewerFiles )
{
    ScopedProjectFileVersion version( "2026.06.0" );

    auto track = readLegacyObject<RimWellLogTrack>( legacyTrackXml );

    EXPECT_TRUE( track->isPropertyAxisEnabled() );
    EXPECT_FALSE( track->isLogarithmicScale() );
}
