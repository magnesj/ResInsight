/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026 Equinor ASA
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

#include "RiaNNCTools.h"

#include "RigCell.h"
#include "RigEclipseCaseData.h"
#include "RigMainGrid.h"

namespace
{
RiaNNCCell cellInfo( const RigCell& cell )
{
    const RigGridBase* hostGrid = cell.hostGrid();

    size_t i = 0;
    size_t j = 0;
    size_t k = 0;
    if ( !hostGrid->ijkFromCellIndex( cell.gridLocalCellIndex(), &i, &j, &k ) )
    {
        i = 0;
        j = 0;
        k = 0;
    }

    return { hostGrid->gridIndex(), i, j, k };
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RiaNNCTools::hasConnectionData( const RigEclipseCaseData* caseData )
{
    return caseData && caseData->mainGrid();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
size_t RiaNNCTools::connectionCount( RigEclipseCaseData& caseData )
{
    return caseData.mainGrid()->nncData()->allConnections().size();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RiaNNCConnection RiaNNCTools::connection( RigEclipseCaseData& caseData, size_t connectionIndex )
{
    RigMainGrid*         mainGrid = caseData.mainGrid();
    const RigConnection& conn     = mainGrid->nncData()->allConnections()[connectionIndex];

    return { cellInfo( mainGrid->cell( conn.c1GlobIdx() ) ), cellInfo( mainGrid->cell( conn.c2GlobIdx() ) ) };
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<RiaNNCProperty> RiaNNCTools::properties( RigEclipseCaseData& caseData )
{
    RigNNCData* nncData = caseData.mainGrid()->nncData();

    std::vector<RiaNNCProperty> result;
    for ( auto type :
          { RigNNCData::NNCResultType::NNC_DYNAMIC, RigNNCData::NNCResultType::NNC_STATIC, RigNNCData::NNCResultType::NNC_GENERATED } )
    {
        for ( const QString& name : nncData->availableProperties( type ) )
        {
            result.push_back( { name, type } );
        }
    }

    return result;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<std::vector<double>>* RiaNNCTools::dynamicValues( RigEclipseCaseData& caseData, const QString& propertyName )
{
    return caseData.mainGrid()->nncData()->dynamicConnectionScalarResultByName( propertyName );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<double>*
    RiaNNCTools::values( RigEclipseCaseData& caseData, RigNNCData::NNCResultType type, const QString& propertyName, size_t timeStep )
{
    const RigNNCData* nncData = caseData.mainGrid()->nncData();

    switch ( type )
    {
        case RigNNCData::NNCResultType::NNC_STATIC:
            return nncData->staticConnectionScalarResultByName( propertyName );
        case RigNNCData::NNCResultType::NNC_DYNAMIC:
            return nncData->dynamicConnectionScalarResultByName( propertyName, timeStep );
        case RigNNCData::NNCResultType::NNC_GENERATED:
            return nncData->generatedConnectionScalarResultByName( propertyName, timeStep );
    }

    return nullptr;
}
