#include "gtest/gtest.h"

#include "RimCellFilter.h"
#include "RimCellFilterCollection.h"
#include "RimFishbones.h"
#include "RimObsoleteFieldsTestTools.h"
#include "RimPerforationInterval.h"
#include "RimProject.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

using namespace RimObsoleteTestTools;

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTrackETest, FishbonesSubsLocationMovedToValveLocations )
{
    ScopedProjectFileVersion version( "2018.01.0" );

    auto fishbones = readLegacyObject<RimFishbones>(
        "<FishbonesMultipleSubs><SubsLocationMode>FB_SUB_SPACING</SubsLocationMode><RangeStart>150</RangeStart><RangeEnd>300</RangeEnd>"
        "<RangeSubSpacing>10</RangeSubSpacing></FishbonesMultipleSubs>" );

    const QString xml = fishbones->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<LocationMode>VALVE_SPACING</LocationMode>" ) ) << xml.toStdString();
    EXPECT_TRUE( xml.contains( "<ValveSpacing>10</ValveSpacing>" ) ) << xml.toStdString();
    EXPECT_FALSE( xml.contains( "SubsLocationMode" ) );
    EXPECT_FALSE( xml.contains( "RangeSubSpacing" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTrackETest, PerforationWithoutStartOfHistoryGetsCustomStartDate )
{
    ScopedProjectFileVersion version( "2020.01.0" );

    auto perforation = readLegacyObject<RimPerforationInterval>( "<Perforation><StartOfHistory>false</StartOfHistory></Perforation>" );
    EXPECT_TRUE( perforation->xmlCapability()->writeObjectToXmlString().contains( "<UseCustomStartDate>True </UseCustomStartDate>" ) );

    auto unchanged = readLegacyObject<RimPerforationInterval>( "<Perforation><StartOfHistory>true</StartOfHistory></Perforation>" );
    EXPECT_TRUE( unchanged->xmlCapability()->writeObjectToXmlString().contains( "<UseCustomStartDate>False </UseCustomStartDate>" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTrackETest, RangeFiltersMovedToCellFilters )
{
    ScopedProjectFileVersion version( "2022.01.0" );

    auto collection = readLegacyObject<RimCellFilterCollection>(
        "<CellFilterCollection><RangeFilters><CellRangeFilter/><CellRangeFilter/></RangeFilters></CellFilterCollection>" );

    EXPECT_EQ( 2u, collection->filters().size() );
    EXPECT_FALSE( collection->xmlCapability()->writeObjectToXmlString().contains( "RangeFilters" ) );
}
