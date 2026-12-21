#include "gtest/gtest.h"

#include "RimEnsembleCurveFilter.h"
#include "RimMainPlotCollection.h"
#include "RimObservedFmuRftData.h"
#include "RimObsoleteFieldsTestTools.h"
#include "RimProject.h"
#include "RimSummaryPlotCollection.h"

#include "cafFilePath.h"
#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

using namespace RimObsoleteTestTools;
#include <utility>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsPlotsTest, EnsembleCurveFilterMinMaxMovedToValueRange )
{
    ScopedProjectFileVersion version( "2024.01.0" );

    auto filter = readLegacyObject<RimEnsembleCurveFilter>(
        "<RimEnsembleCurveFilter><MinValue>2</MinValue><MaxValue>5</MaxValue></RimEnsembleCurveFilter>" );

    auto* range = dynamic_cast<caf::PdmField<std::pair<double, double>>*>( filter->findField( "ValueRange" ) );
    ASSERT_TRUE( range != nullptr );
    EXPECT_DOUBLE_EQ( 2.0, range->value().first );
    EXPECT_DOUBLE_EQ( 5.0, range->value().second );

    // The obsolete fields are never written back
    const QString xml = filter->xmlCapability()->writeObjectToXmlString();
    EXPECT_FALSE( xml.contains( "MinValue" ) ) << xml.toStdString();
    EXPECT_FALSE( xml.contains( "MaxValue" ) ) << xml.toStdString();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsPlotsTest, EnsembleCurveFilterMinMaxIgnoredForNewerFiles )
{
    ScopedProjectFileVersion version( "2026.06.0" );

    auto filter = readLegacyObject<RimEnsembleCurveFilter>(
        "<RimEnsembleCurveFilter><MinValue>2</MinValue><MaxValue>5</MaxValue></RimEnsembleCurveFilter>" );

    auto* range = dynamic_cast<caf::PdmField<std::pair<double, double>>*>( filter->findField( "ValueRange" ) );
    ASSERT_TRUE( range != nullptr );
    EXPECT_DOUBLE_EQ( 0.0, range->value().first );
    EXPECT_DOUBLE_EQ( 0.0, range->value().second );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsPlotsTest, ObservedFmuRftDataDirectoryMovedToObservedFolder )
{
    auto data = readLegacyObject<RimObservedFmuRftData>( "<ObservedFmuRftData><Directory>/some/folder</Directory></ObservedFmuRftData>" );

    auto* folder = dynamic_cast<caf::PdmField<caf::FilePath>*>( data->findField( "ObservedFolder" ) );
    ASSERT_TRUE( folder != nullptr );
    EXPECT_EQ( QString( "/some/folder" ), folder->value().path() );

    EXPECT_FALSE( data->xmlCapability()->writeObjectToXmlString().contains( "<Directory>" ) );
}

//--------------------------------------------------------------------------------------------------
/// Scripts use the summary plot collection as entry point, so it must exist and stay out of the file
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsPlotsTest, MainPlotCollectionKeepsSummaryPlotCollectionForScripting )
{
    auto collection = readLegacyObject<RimMainPlotCollection>( "<MainPlotCollection><SummaryPlotCollection/></MainPlotCollection>" );

    EXPECT_EQ( 1u, collection->descendantsOfType<RimSummaryPlotCollection>().size() );
    EXPECT_FALSE( collection->xmlCapability()->writeObjectToXmlString().contains( "SummaryPlotCollection" ) );
}
