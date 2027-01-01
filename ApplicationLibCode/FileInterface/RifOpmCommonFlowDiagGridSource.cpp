/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026- Equinor ASA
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

#include "RifOpmCommonFlowDiagGridSource.h"

#include "RiaLogging.h"

#include "RifEgridReader.h"

#include <algorithm>
#include <tuple>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifOpmCommonFlowDiagGridSource::RifOpmCommonFlowDiagGridSource( const std::string& gridFileName )
{
    // RifEgridReader only indexes the file and reads small topology arrays (GRIDHEAD, ACTNUM, LGR info) when opened. COORD and ZCORN are
    // loaded lazily on the first geometry access, which is never done here.
    const RifEgridReader mainGrid( gridFileName );
    m_grids.push_back( std::make_unique<RifEgridReader>( mainGrid ) );

    m_lgrNames   = mainGrid.lgrNames();
    m_lgrParents = mainGrid.lgrParentNames();

    for ( const auto& lgrName : m_lgrNames )
    {
        m_grids.push_back( std::make_unique<RifEgridReader>( mainGrid.localGrid( lgrName ) ) );
    }

    if ( mainGrid.hasArray( "NNA1" ) )
    {
        RiaLogging::warning( "Flow diagnostics: NNCs between local grids are not supported for opm-common grid import, and are ignored." );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifOpmCommonFlowDiagGridSource::~RifOpmCommonFlowDiagGridSource() = default;

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifOpmCommonFlowDiagGridSource::numGrids() const
{
    return static_cast<int>( m_grids.size() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::string RifOpmCommonFlowDiagGridSource::gridName( int gridID ) const
{
    if ( gridID == 0 ) return "";

    return m_lgrNames[gridID - 1];
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::array<int, 3> RifOpmCommonFlowDiagGridSource::dimensions( int gridID ) const
{
    return m_grids[gridID]->dimension();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<int> RifOpmCommonFlowDiagGridSource::activeToGlobal( int gridID ) const
{
    // Only matrix active cells, also for dual porosity, matching resdata's matrix active cells
    const auto& grid = *m_grids[gridID];

    std::vector<int> globalIndexes;
    for ( int globalIndex = 0; globalIndex < grid.cellCount(); globalIndex++ )
    {
        if ( grid.isMatrixActive( globalIndex ) ) globalIndexes.push_back( globalIndex );
    }

    return globalIndexes;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<bool> RifOpmCommonFlowDiagGridSource::activeIsSubdivided( int gridID ) const
{
    const auto dims = dimensions( gridID );

    std::vector<bool> isGlobalCellSubdivided( static_cast<size_t>( dims[0] ) * dims[1] * dims[2], false );
    for ( int lgrIndex = 0; lgrIndex < static_cast<int>( m_lgrNames.size() ); lgrIndex++ )
    {
        if ( parentGridId( lgrIndex ) != gridID ) continue;

        for ( int hostCell : m_grids[lgrIndex + 1]->hostCellIndices() )
        {
            if ( hostCell >= 0 && hostCell < static_cast<int>( isGlobalCellSubdivided.size() ) ) isGlobalCellSubdivided[hostCell] = true;
        }
    }

    const auto        globalIndexes = activeToGlobal( gridID );
    std::vector<bool> isSubdivided( globalIndexes.size() );
    for ( size_t activeIndex = 0; activeIndex < globalIndexes.size(); activeIndex++ )
    {
        isSubdivided[activeIndex] = isGlobalCellSubdivided[globalIndexes[activeIndex]];
    }

    return isSubdivided;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<Opm::ECLGraphNNC> RifOpmCommonFlowDiagGridSource::nncs() const
{
    std::vector<Opm::ECLGraphNNC> nncs;

    for ( int gridID = 0; gridID < numGrids(); gridID++ )
    {
        // nncConnections() lists NNC1/NNC2 (TRANNNC) followed by NNCG/NNCL (TRANGL). The input index is the position
        // within each of these arrays, as used by resdata to map NNC flux vectors in restart files.
        int nncIndex       = 0;
        int globalNncIndex = 0;

        for ( const auto& c : m_grids[gridID]->nncConnections( gridID ) )
        {
            const bool isGlobalLocal = c.grid1Id != gridID;
            const int  inputIndex    = isGlobalLocal ? globalNncIndex++ : nncIndex++;

            nncs.push_back( { c.grid1Id, c.grid2Id, c.grid1CellNumber - 1, c.grid2CellNumber - 1, c.transmissibility, inputIndex } );
        }
    }

    // Same ordering as resdata's ecl_nnc_export()
    std::sort( nncs.begin(),
               nncs.end(),
               []( const Opm::ECLGraphNNC& a, const Opm::ECLGraphNNC& b )
               { return std::tie( a.grid1, a.grid2, a.glob1, a.glob2 ) < std::tie( b.grid1, b.grid2, b.glob1, b.glob2 ); } );

    return nncs;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifOpmCommonFlowDiagGridSource::parentGridId( int lgrIndex ) const
{
    if ( lgrIndex >= static_cast<int>( m_lgrParents.size() ) ) return 0;

    auto it = std::find( m_lgrNames.begin(), m_lgrNames.end(), m_lgrParents[lgrIndex] );
    if ( it == m_lgrNames.end() ) return 0;

    return static_cast<int>( std::distance( m_lgrNames.begin(), it ) ) + 1;
}
