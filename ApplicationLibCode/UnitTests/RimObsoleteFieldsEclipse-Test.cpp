/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026-     Equinor ASA
//
//  ResInsight is free software: you can redistribute it and/or modify
//  it under the terms of the GNU General Public License as published by
//  the Free Software Foundation, either version 3 of the License, or
//  (at your option) any later version.
//
//  ResInsight is distributed in the hope that it will be useful, but WITHOUT ANY
//  WARRANTY; without even the implied warranty of MERCHANTABILITY or
//  FITNESS FOR A PARTICULAR PURPOSE.
//
//  See the GNU General Public License at <http://www.gnu.org/licenses/gpl.html>
//  for more details.
//
/////////////////////////////////////////////////////////////////////////////////

#include "gtest/gtest.h"

#include "RimCellEdgeColors.h"
#include "RimGridCalculation.h"
#include "RimObsoleteFieldsTestTools.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

using namespace RimObsoleteTestTools;

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsEclipseTest, GridCalculationAllDestinationCaseBecomesAllCases )
{
    auto calculation =
        readLegacyObject<RimGridCalculation>( "<RimGridCalculation><AllDestinationCase>True</AllDestinationCase></RimGridCalculation>" );

    const QString xml = calculation->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<AdditionalCasesType>ALL_CASES</AdditionalCasesType>" ) ) << xml.toStdString();

    // The obsolete field is never written back
    EXPECT_FALSE( xml.contains( "AllDestinationCase" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsEclipseTest, GridCalculationWithoutAllDestinationCaseKeepsAdditionalCasesType )
{
    auto calculation =
        readLegacyObject<RimGridCalculation>( "<RimGridCalculation><AllDestinationCase>False</AllDestinationCase></RimGridCalculation>" );

    EXPECT_FALSE( calculation->xmlCapability()->writeObjectToXmlString().contains( "ALL_CASES" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsEclipseTest, CellEdgeResultNamesAreNormalizedWhenMigrated )
{
    auto edgeColors =
        readLegacyObject<RimCellEdgeColors>( "<CellEdgeResultSlot><SingleVarEdgeResult><ResultSlot><ResultVariable>Formation "
                                             "Allen</ResultVariable></ResultSlot></SingleVarEdgeResult></CellEdgeResultSlot>" );

    const QString xml = edgeColors->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<SelectedProperties>Formation Allan" ) ) << xml.toStdString();
    EXPECT_FALSE( xml.contains( "SingleVarEdgeResult" ) );
}