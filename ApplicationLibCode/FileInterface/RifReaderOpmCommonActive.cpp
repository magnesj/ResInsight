/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2024 Equinor ASA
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

#include "RifReaderOpmCommonActive.h"

#include "RiaLogging.h"
#include "RiaQStringFormatter.h"
#include "RiaStdStringTools.h"

#include "EclipseGridIO/RifEclipseGrid.h"
#include "RifOpmRadialGridTools.h"

#include "RigActiveCellGrid.h"
#include "RigActiveCellInfo.h"
#include "RigActiveCellLocalGrid.h"
#include "RigEclipseCaseData.h"

#include "cafProgressInfo.h"

#include <QStringList>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifReaderOpmCommonActive::RifReaderOpmCommonActive()
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifReaderOpmCommonActive::~RifReaderOpmCommonActive()
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifReaderOpmCommonActive::importGrid( RigMainGrid* /* mainGrid*/, RigEclipseCaseData* eclipseCaseData )
{
    RigActiveCellGrid* activeGrid = new RigActiveCellGrid();
    eclipseCaseData->setMainGrid( activeGrid );

    caf::ProgressInfo progInfo( 4, "Importing Eclipse Grid" );

    RifEclipseGrid opmGrid( m_gridFileName );

    if ( opmGrid.isRadial() )
    {
        QString txt = QString( "Radial grid detected in file '%1'. This grid reader (opm-common with only active cells) does not support "
                               "radial grids. Adjust grid reader in Preferences. The grid is imported as estimated Cartesian grid." )
                          .arg( QString::fromStdString( m_gridFileName ) );

        RiaLogging::warning( txt.toStdString() );
    }

    const auto& dims = opmGrid.dimension();
    activeGrid->setCellCounts( cvf::Vec3st( dims[0], dims[1], dims[2] ) );
    activeGrid->setGridName( "Main grid" );
    activeGrid->setDualPorosity( opmGrid.porosityMode() > 0 );

    // assign grid unit, if found (1 = Metric, 2 = Field, 3 = Lab)
    // Note: Accepts "m" or "M" as abbreviation for "METRES" (METRIC units)
    auto gridUnitStr = RiaStdStringTools::toUpper( opmGrid.gridUnit() );
    if ( gridUnitStr.starts_with( 'M' ) )
    {
        m_gridUnit = 1;
        RiaLogging::debug( std::format( "Grid unit from EGRID file: '{}' (interpreted as METRIC)", opmGrid.gridUnit() ) );
    }
    else if ( gridUnitStr.starts_with( 'F' ) )
    {
        m_gridUnit = 2;
        RiaLogging::debug( std::format( "Grid unit from EGRID file: '{}' (interpreted as FIELD)", opmGrid.gridUnit() ) );
    }
    else if ( gridUnitStr.starts_with( 'C' ) )
    {
        m_gridUnit = 3;
        RiaLogging::debug( std::format( "Grid unit from EGRID file: '{}' (interpreted as LAB)", opmGrid.gridUnit() ) );
    }
    else if ( !gridUnitStr.empty() )
    {
        RiaLogging::warning( std::format( "Unknown grid unit from EGRID file: '{}'", opmGrid.gridUnit() ) );
    }

    auto totalCellCount           = opmGrid.cellCount();
    auto totalActiveCellCount     = opmGrid.activeCellCount();
    auto globalMatrixActiveSize   = opmGrid.matrixActiveCellCount();
    auto globalFractureActiveSize = opmGrid.fractureActiveCellCount();

    const auto& lgr_names = opmGrid.lgrNames();
    m_gridNames.clear();
    m_gridNames.push_back( "global" );
    m_gridNames.insert( m_gridNames.end(), lgr_names.begin(), lgr_names.end() );
    const auto& lgr_parent_names = opmGrid.lgrParentNames();
    const int   numLGRs          = (int)lgr_names.size();

    std::vector<RifEclipseGrid> lgrGrids;

    // init LGR grids
    for ( int lgrIdx = 0; lgrIdx < numLGRs; lgrIdx++ )
    {
        lgrGrids.emplace_back( opmGrid.localGrid( lgr_names[lgrIdx] ) );
        RigActiveCellLocalGrid* localGrid = new RigActiveCellLocalGrid( activeGrid );

        const auto& lgrDims = lgrGrids[lgrIdx].dimension();
        localGrid->setCellCounts( cvf::Vec3st( lgrDims[0], lgrDims[1], lgrDims[2] ) );
        localGrid->setGridId( lgrIdx + 1 );
        localGrid->setGridName( lgr_names[lgrIdx] );
        localGrid->setIndexToStartOfCells( totalCellCount );
        activeGrid->addLocalGrid( localGrid );

        totalCellCount += lgrGrids[lgrIdx].cellCount();
        totalActiveCellCount += lgrGrids[lgrIdx].activeCellCount();
    }

    activeGrid->setTotalActiveCellCount( totalActiveCellCount );

    // active cell information
    {
        RigActiveCellInfo* activeCellInfo         = eclipseCaseData->activeCellInfo( RiaDefines::PorosityModelType::MATRIX_MODEL );
        RigActiveCellInfo* fractureActiveCellInfo = eclipseCaseData->activeCellInfo( RiaDefines::PorosityModelType::FRACTURE_MODEL );

        activeCellInfo->setReservoirCellCount( totalCellCount );
        fractureActiveCellInfo->setReservoirCellCount( totalCellCount );
        activeCellInfo->setGridCount( 1 + numLGRs );
        fractureActiveCellInfo->setGridCount( 1 + numLGRs );

        auto task = progInfo.task( "Getting Active Cell Information" );

        for ( int lgrIdx = 0; lgrIdx < numLGRs; lgrIdx++ )
        {
            globalMatrixActiveSize += lgrGrids[lgrIdx].matrixActiveCellCount();
            globalFractureActiveSize += lgrGrids[lgrIdx].fractureActiveCellCount();
        }

        // Dual porosity models define the active cells by PORV in the INIT file, see RifReaderOpmCommon. For other models, only use PORV
        // when init file and grid file disagrees with number of active cells.
        if ( opmGrid.porosityMode() > 0 || !verifyActiveCellInfo( globalMatrixActiveSize, globalFractureActiveSize ) )
        {
            updateActiveCellInfo( eclipseCaseData, opmGrid, lgrGrids, activeGrid );
        }

        globalMatrixActiveSize   = opmGrid.matrixActiveCellCount();
        globalFractureActiveSize = opmGrid.fractureActiveCellCount();

        activeCellInfo->setGridActiveCellCounts( 0, globalMatrixActiveSize );
        fractureActiveCellInfo->setGridActiveCellCounts( 0, globalFractureActiveSize );

        transferActiveCells( opmGrid, 0, eclipseCaseData, 0, 0 );
        size_t cellCount = opmGrid.cellCount();

        for ( int lgrIdx = 0; lgrIdx < numLGRs; lgrIdx++ )
        {
            auto& lgrGrid = lgrGrids[lgrIdx];
            transferActiveCells( lgrGrid, cellCount, eclipseCaseData, globalMatrixActiveSize, globalFractureActiveSize );
            cellCount += lgrGrid.cellCount();
            globalMatrixActiveSize += lgrGrid.matrixActiveCellCount();
            globalFractureActiveSize += lgrGrid.fractureActiveCellCount();
            activeCellInfo->setGridActiveCellCounts( lgrIdx + 1, lgrGrid.matrixActiveCellCount() );
            fractureActiveCellInfo->setGridActiveCellCounts( lgrIdx + 1, lgrGrid.fractureActiveCellCount() );
        }

        activeCellInfo->computeDerivedData();
        fractureActiveCellInfo->computeDerivedData();
    }

    // grid geometry
    {
        RiaLogging::info( std::format( "Loading {} active of {} total cells in main grid.",
                                       RiaStdStringTools::formatThousandGrouping( opmGrid.activeCellCount() ),
                                       RiaStdStringTools::formatThousandGrouping( opmGrid.cellCount() ) ),
                          "RifReaderOpmCommonActive" );

        auto task = progInfo.task( "Loading Active Cell Main Grid Geometry" );
        transferActiveGeometry( opmGrid, opmGrid, activeGrid, activeGrid, eclipseCaseData );

        bool hasParentInfo = ( lgr_parent_names.size() >= (size_t)numLGRs );

        auto task2 = progInfo.task( "Loading Active Cell LGR Grid Geometry" );

        for ( int lgrIdx = 0; lgrIdx < numLGRs; lgrIdx++ )
        {
            RiaLogging::info( std::format( "Loading {} active of {} total cells in LGR grid {}.",
                                           RiaStdStringTools::formatThousandGrouping( lgrGrids[lgrIdx].activeCellCount() ),
                                           RiaStdStringTools::formatThousandGrouping( lgrGrids[lgrIdx].cellCount() ),
                                           lgrIdx + 1 ),
                              "RifReaderOpmCommonActive" );

            RigGridBase* parentGrid = hasParentInfo ? activeGrid->gridByName( lgr_parent_names[lgrIdx] ) : activeGrid;

            RigActiveCellLocalGrid* localGrid = dynamic_cast<RigActiveCellLocalGrid*>( activeGrid->gridById( lgrIdx + 1 ) );
            if ( localGrid != nullptr )
            {
                localGrid->setParentGrid( parentGrid );
                transferActiveGeometry( opmGrid, lgrGrids[lgrIdx], activeGrid, localGrid, eclipseCaseData );
            }
        }
    }

    activeGrid->initAllSubGridsParentGridPointer();

    if ( isNNCsEnabled() )
    {
        auto task = progInfo.task( "Loading NNC data" );
        transferStaticNNCData( opmGrid, lgrGrids, activeGrid );
    }

    applyMapAxes( opmGrid, activeGrid );

    return true;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RifReaderOpmCommonActive::transferActiveGeometry( RifEclipseGrid&     opmMainGrid,
                                                       RifEclipseGrid&     opmGrid,
                                                       RigActiveCellGrid*  activeGrid,
                                                       RigGridBase*        localGrid,
                                                       RigEclipseCaseData* eclipseCaseData )
{
    int    cellCount      = opmGrid.activeCellCount();
    size_t cellStartIndex = activeGrid->totalCellCount();
    size_t nodeStartIndex = activeGrid->nodes().size();

    const bool invalidateLongPyramidCells = invalidateLongThinCells();

    RigCell defaultCell;
    defaultCell.setHostGrid( localGrid );
    for ( size_t i = 0; i < 8; i++ )
        defaultCell.cornerIndices()[i] = 0;

    std::span<cvf::Vec3d> riNodes = activeGrid->allocateNodes( 8 * static_cast<size_t>( cellCount ) );
    activeGrid->setTotalCellCount( cellStartIndex + opmGrid.cellCount() );
    auto& riCells = activeGrid->nativeCells();

    opmGrid.loadGeometry();

    const bool  isRadialGrid          = opmGrid.isRadial();
    const auto& gridDimension         = opmGrid.dimension();
    const auto& hostCellGlobalIndices = opmGrid.hostCellIndices();

    // Compute the center of the LGR radial grid cells for each K layer
    auto radialGridCenterTopLayerOpm = isRadialGrid ? RifOpmRadialGridTools::computeXyCenterForTopOfCells( opmMainGrid, opmGrid, localGrid )
                                                    : std::map<int, std::pair<double, double>>();

    const auto& cornerIndexMapping = cvf::StructGridInterface::reservoirSimulatorCornerIndexMapping();

    std::map<int, int> activeCellMap;
    int                nativeIdx = 0;

    // non-parallel loop to set up and initialize things so that we can run in parallel later
    for ( int opmCellIndex = 0; opmCellIndex < opmGrid.cellCount(); opmCellIndex++ )
    {
        if ( !opmGrid.isActive( opmCellIndex ) ) continue;

        auto opmIJK                          = opmGrid.ijkFromGlobalIndex( opmCellIndex );
        auto localIndex                      = localGrid->cellIndexFromIJK( opmIJK[0], opmIJK[1], opmIJK[2] );
        riCells[cellStartIndex + localIndex] = defaultCell;
        activeCellMap[opmCellIndex]          = nativeIdx++;
    }

#pragma omp parallel for
    for ( int opmCellIndex = 0; opmCellIndex < opmGrid.cellCount(); opmCellIndex++ )
    {
        if ( !opmGrid.isActive( opmCellIndex ) ) continue;

        auto opmIJK = opmGrid.ijkFromGlobalIndex( opmCellIndex );

        double xCenterCoordOpm = 0.0;
        double yCenterCoordOpm = 0.0;

        if ( isRadialGrid && radialGridCenterTopLayerOpm.contains( opmIJK[2] ) )
        {
            const auto& [xCenter, yCenter] = radialGridCenterTopLayerOpm[opmIJK[2]];
            xCenterCoordOpm                = xCenter;
            yCenterCoordOpm                = yCenter;
        }

        auto     localIndex = localGrid->cellIndexFromIJK( opmIJK[0], opmIJK[1], opmIJK[2] );
        RigCell& cell       = riCells[cellStartIndex + localIndex];
        cell.setGridLocalCellIndex( localIndex );

        // parent cell index
        if ( ( hostCellGlobalIndices.size() > (size_t)opmCellIndex ) && hostCellGlobalIndices[opmCellIndex] >= 0 )
        {
            cell.setParentCellIndex( hostCellGlobalIndices[opmCellIndex] );
        }
        else
        {
            cell.setParentCellIndex( cvf::UNDEFINED_SIZE_T );
        }

        // corner coordinates
        std::array<double, 8> opmX{};
        std::array<double, 8> opmY{};
        std::array<double, 8> opmZ{};
        opmGrid.cellCorners( opmCellIndex, opmX, opmY, opmZ );

        // Each cell has 8 nodes, use active cell index and multiply to find first node index for cell
        auto localNodeIndex   = activeCellMap[opmCellIndex] * 8;
        auto riNodeStartIndex = nodeStartIndex + localNodeIndex;

        for ( size_t opmNodeIndex = 0; opmNodeIndex < 8; opmNodeIndex++ )
        {
            auto   riCornerIndex = cornerIndexMapping[opmNodeIndex];
            size_t riNodeIndex   = riNodeStartIndex + riCornerIndex;

            auto& riNode = riNodes[riNodeIndex - nodeStartIndex];
            riNode.x()   = opmX[opmNodeIndex] + xCenterCoordOpm;
            riNode.y()   = opmY[opmNodeIndex] + yCenterCoordOpm;
            riNode.z()   = -opmZ[opmNodeIndex];

            cell.cornerIndices()[riCornerIndex] = riNodeIndex;

            // First grid dimension is radius, check if cell are at the outer-most slice
            if ( isRadialGrid && !hostCellGlobalIndices.empty() && ( gridDimension[0] - 1 == opmIJK[0] ) )
            {
                auto hostCellIndex = hostCellGlobalIndices[opmCellIndex];

                RifOpmRadialGridTools::lockToHostPillars( riNode,
                                                          opmMainGrid,
                                                          opmGrid,
                                                          opmIJK,
                                                          hostCellIndex,
                                                          opmCellIndex,
                                                          opmNodeIndex,
                                                          xCenterCoordOpm,
                                                          yCenterCoordOpm );
            }
        }

        if ( invalidateLongPyramidCells )
        {
            cell.setInvalid( cell.isLongPyramidCell() );
        }
    }

    // subgrid pointers
    RigLocalGrid* realLocalGrid = dynamic_cast<RigLocalGrid*>( localGrid );
    RigGridBase*  parentGrid    = realLocalGrid != nullptr ? realLocalGrid->parentGrid() : nullptr;

    if ( parentGrid != nullptr )
    {
        for ( auto localCellInGlobalIdx : hostCellGlobalIndices )
        {
            auto& cell = parentGrid->cell( localCellInGlobalIdx );
            if ( !cell.isInvalid() ) cell.setSubGrid( realLocalGrid );
        }
    }
}
