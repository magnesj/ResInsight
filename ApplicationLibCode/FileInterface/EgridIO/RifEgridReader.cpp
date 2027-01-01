/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2027-     Equinor ASA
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

#include "RifEgridReader.h"

#include "opm/io/eclipse/EInit.hpp"
#include "opm/io/eclipse/EclFile.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <stdexcept>

namespace
{
const std::string MAIN_GRID_NAME = "global";

constexpr int MATRIX_BIT   = 1;
constexpr int FRACTURE_BIT = 2;
} // namespace

//--------------------------------------------------------------------------------------------------
/// The parts of the file shared between the main grid and the LGRs
//--------------------------------------------------------------------------------------------------
struct RifEgridReader::FileContent
{
    explicit FileContent( const std::filesystem::path& gridFilePath );

    Opm::EclIO::EInit* initFile();

    std::filesystem::path path;
    Opm::EclIO::EclFile   file;

    // Array indices per grid section, the last occurrence of a name wins
    std::map<std::string, std::map<std::string, int>> sections;

    std::vector<std::string> lgrNames;
    std::vector<std::string> lgrParentNames;

    int                                  porosityMode = -1;
    std::string                          gridUnit;
    std::string                          mapUnits;
    std::optional<std::array<double, 6>> mapAxes;

    std::unique_ptr<Opm::EclIO::EInit> init;
};

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifEgridReader::FileContent::FileContent( const std::filesystem::path& gridFilePath )
    : path( gridFilePath )
    , file( gridFilePath.string() )
{
    const auto arrays = file.getList();

    std::string currentGrid  = MAIN_GRID_NAME;
    double      lengthFactor = 1.0;

    for ( int index = 0; index < static_cast<int>( arrays.size() ); index++ )
    {
        const auto& arrayName = std::get<0>( arrays[index] );

        if ( arrayName == "LGR" )
        {
            currentGrid = file.get<std::string>( index ).at( 0 );
            lgrNames.push_back( currentGrid );
        }
        else if ( arrayName == "ENDLGR" )
        {
            currentGrid = MAIN_GRID_NAME;

            // LGRPARNT is omitted for LGRs in the main grid
            lgrParentNames.resize( std::max( lgrParentNames.size(), lgrNames.size() ) );
        }
        else if ( arrayName == "LGRPARNT" )
        {
            lgrParentNames.push_back( file.get<std::string>( index ).at( 0 ) );
        }
        else if ( arrayName == "NNCHEAD" )
        {
            const int lgrNumber = file.get<int>( index ).at( 1 );
            currentGrid         = lgrNumber == 0 ? MAIN_GRID_NAME : lgrNames.at( lgrNumber - 1 );
        }
        else if ( arrayName == "GRIDUNIT" )
        {
            gridUnit = file.get<std::string>( index ).at( 0 );
        }
        else if ( arrayName == "MAPUNITS" )
        {
            mapUnits = file.get<std::string>( index ).at( 0 );

            // Unknown units are not an error, the map axes are left unscaled
            if ( mapUnits == "METRES" )
                lengthFactor = 1.0;
            else if ( mapUnits == "FEET" )
                lengthFactor = 0.3048;
            else if ( mapUnits == "CM" )
                lengthFactor = 0.01;
        }
        else if ( arrayName == "MAPAXES" )
        {
            const auto& values = file.get<float>( index );

            std::array<double, 6> axes{};
            for ( size_t i = 0; i < std::min( axes.size(), values.size() ); i++ )
            {
                axes[i] = values[i] * lengthFactor;
            }
            mapAxes = axes;
        }
        else if ( arrayName == "FILEHEAD" && currentGrid == MAIN_GRID_NAME )
        {
            const auto& fileHead = file.get<int>( index );
            if ( fileHead.size() > 5 ) porosityMode = fileHead[5];
        }
        else
        {
            sections[currentGrid][arrayName] = index;
        }
    }
}

//--------------------------------------------------------------------------------------------------
/// Returns nullptr if there is no INIT file
//--------------------------------------------------------------------------------------------------
Opm::EclIO::EInit* RifEgridReader::FileContent::initFile()
{
    if ( !init )
    {
        auto initPath = path.parent_path() / path.stem();
        initPath += file.formattedInput() ? ".FINIT" : ".INIT";

        if ( !std::filesystem::exists( initPath ) ) return nullptr;

        init = std::make_unique<Opm::EclIO::EInit>( initPath.string() );
    }

    return init.get();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifEgridReader::RifEgridReader( const std::filesystem::path& gridFilePath )
    : RifEgridReader( std::make_shared<FileContent>( gridFilePath ), MAIN_GRID_NAME )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifEgridReader::RifEgridReader( std::shared_ptr<FileContent> fileContent, const std::string& gridName )
    : m_file( std::move( fileContent ) )
    , m_name( gridName )
{
    auto& file = m_file->file;

    const int gridHeadIndex = arrayIndex( "GRIDHEAD" );
    if ( gridHeadIndex < 0 ) throw std::runtime_error( "No GRIDHEAD found for grid " + m_name );

    const auto& gridHead = file.get<int>( gridHeadIndex );
    m_dimension          = { gridHead.at( 1 ), gridHead.at( 2 ), gridHead.at( 3 ) };
    m_isRadial           = gridHead.size() > 26 && gridHead[26] > 0;

    const int reservoirCount = gridHead.size() > 24 ? gridHead[24] : 1;

    // COORDSYS gives the one based K layer range of each reservoir
    m_reservoirIndexOfLayer.assign( m_dimension[2], 0 );
    if ( const int coordSysIndex = arrayIndex( "COORDSYS" ); coordSysIndex >= 0 )
    {
        const auto& coordSys = file.get<int>( coordSysIndex );
        for ( int reservoir = 0; reservoir < reservoirCount; reservoir++ )
        {
            const int firstLayer = std::max( coordSys.at( reservoir * 6 ), 1 );
            const int lastLayer  = std::min( coordSys.at( reservoir * 6 + 1 ), m_dimension[2] );

            for ( int layer = firstLayer - 1; layer < lastLayer; layer++ )
            {
                m_reservoirIndexOfLayer[layer] = reservoir;
            }
        }
    }

    if ( const int hostNumIndex = arrayIndex( "HOSTNUM" ); hostNumIndex >= 0 )
    {
        const auto& hostNum = file.get<int>( hostNumIndex );
        m_hostCellIndices.reserve( hostNum.size() );
        for ( int value : hostNum )
        {
            m_hostCellIndices.push_back( value - 1 );
        }
    }

    if ( const int actNumIndex = arrayIndex( "ACTNUM" ); actNumIndex >= 0 )
    {
        setActiveCells( file.get<int>( actNumIndex ) );
    }
    else
    {
        setActiveCells( std::vector<int>( cellCount(), porosityMode() > 0 ? MATRIX_BIT | FRACTURE_BIT : MATRIX_BIT ) );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RifEgridReader RifEgridReader::localGrid( const std::string& lgrName ) const
{
    return RifEgridReader( m_file, lgrName );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::string& RifEgridReader::name() const
{
    return m_name;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<std::string>& RifEgridReader::lgrNames() const
{
    return m_file->lgrNames;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<std::string>& RifEgridReader::lgrParentNames() const
{
    return m_file->lgrParentNames;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::array<int, 3>& RifEgridReader::dimension() const
{
    return m_dimension;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifEgridReader::cellCount() const
{
    return m_dimension[0] * m_dimension[1] * m_dimension[2];
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::array<int, 3> RifEgridReader::ijkFromGlobalIndex( int globalIndex ) const
{
    if ( globalIndex < 0 || globalIndex >= cellCount() ) throw std::invalid_argument( "Global cell index out of range" );

    const int layerSize = m_dimension[0] * m_dimension[1];
    const int inLayer   = globalIndex % layerSize;

    return { inLayer % m_dimension[0], inLayer / m_dimension[0], globalIndex / layerSize };
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifEgridReader::isRadial() const
{
    return m_isRadial;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifEgridReader::porosityMode() const
{
    return m_file->porosityMode;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::string& RifEgridReader::gridUnit() const
{
    return m_file->gridUnit;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::string& RifEgridReader::mapUnits() const
{
    return m_file->mapUnits;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::optional<std::array<double, 6>>& RifEgridReader::mapAxes() const
{
    return m_file->mapAxes;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<int>& RifEgridReader::hostCellIndices() const
{
    return m_hostCellIndices;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifEgridReader::hasArray( const std::string& arrayName ) const
{
    return m_file->file.hasKey( arrayName );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RifEgridReader::setActiveCells( const std::vector<int>& activeCellInfo )
{
    m_activity.assign( cellCount(), 0 );
    m_activeCellCount         = 0;
    m_matrixActiveCellCount   = 0;
    m_fractureActiveCellCount = 0;

    const size_t count = std::min( m_activity.size(), activeCellInfo.size() );
    for ( size_t i = 0; i < count; i++ )
    {
        const int value = activeCellInfo[i];
        if ( value <= 0 ) continue;

        const int activity = porosityMode() == 0 ? MATRIX_BIT : value & ( MATRIX_BIT | FRACTURE_BIT );

        m_activity[i] = activity;
        if ( activity != 0 ) m_activeCellCount++;
        if ( activity & MATRIX_BIT ) m_matrixActiveCellCount++;
        if ( activity & FRACTURE_BIT ) m_fractureActiveCellCount++;
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifEgridReader::isActive( int globalIndex ) const
{
    return m_activity[globalIndex] != 0;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifEgridReader::isMatrixActive( int globalIndex ) const
{
    return ( m_activity[globalIndex] & MATRIX_BIT ) != 0;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RifEgridReader::isFractureActive( int globalIndex ) const
{
    return ( m_activity[globalIndex] & FRACTURE_BIT ) != 0;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifEgridReader::activeCellCount() const
{
    return m_activeCellCount;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifEgridReader::matrixActiveCellCount() const
{
    return m_matrixActiveCellCount;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RifEgridReader::fractureActiveCellCount() const
{
    return m_fractureActiveCellCount;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RifEgridReader::loadGeometry()
{
    if ( !m_coord.empty() ) return;

    const int coordIndex = arrayIndex( "COORD" );
    const int zcornIndex = arrayIndex( "ZCORN" );
    if ( coordIndex < 0 || zcornIndex < 0 ) throw std::runtime_error( "No COORD/ZCORN found for grid " + m_name );

    m_coord = m_file->file.get<float>( coordIndex );
    m_zcorn = m_file->file.get<float>( zcornIndex );

    // Release the file cache, the geometry arrays are large
    m_file->file.clearData();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RifEgridReader::cellCorners( int globalIndex, std::array<double, 8>& x, std::array<double, 8>& y, std::array<double, 8>& z )
{
    cellCorners( ijkFromGlobalIndex( globalIndex ), x, y, z, m_isRadial );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RifEgridReader::cellCorners( const std::array<int, 3>& ijk,
                                  std::array<double, 8>&    x,
                                  std::array<double, 8>&    y,
                                  std::array<double, 8>&    z,
                                  bool                      convertRadial )
{
    loadGeometry();

    const size_t nx = m_dimension[0];
    const size_t ny = m_dimension[1];
    const size_t i  = ijk[0];
    const size_t j  = ijk[1];
    const size_t k  = ijk[2];

    const size_t reservoirOffset = m_reservoirIndexOfLayer.at( k ) * ( nx + 1 ) * ( ny + 1 ) * 6;
    const size_t firstPillar     = reservoirOffset + ( j * ( nx + 1 ) + i ) * 6;

    const std::array<size_t, 4> pillars = { firstPillar, firstPillar + 6, firstPillar + ( nx + 1 ) * 6, firstPillar + ( nx + 1 ) * 6 + 6 };

    const size_t firstZ = k * nx * ny * 8 + j * nx * 4 + i * 2;

    const std::array<size_t, 4> zIndices = { firstZ, firstZ + 1, firstZ + nx * 2, firstZ + nx * 2 + 1 };

    for ( size_t n = 0; n < 4; n++ )
    {
        z[n]     = m_zcorn.at( zIndices[n] );
        z[n + 4] = m_zcorn.at( zIndices[n] + nx * ny * 4 );
    }

    for ( size_t n = 0; n < 4; n++ )
    {
        const size_t p = pillars[n];

        double xTop    = m_coord.at( p );
        double yTop    = m_coord.at( p + 1 );
        double zTop    = m_coord.at( p + 2 );
        double xBottom = m_coord.at( p + 3 );
        double yBottom = m_coord.at( p + 4 );
        double zBottom = m_coord.at( p + 5 );

        if ( convertRadial )
        {
            auto toCartesian = []( double& radiusToX, double& angleToY )
            {
                const double radius = radiusToX;
                const double angle  = angleToY / 180.0 * std::numbers::pi;

                radiusToX = radius * std::cos( angle );
                angleToY  = radius * std::sin( angle );
            };

            toCartesian( xTop, yTop );
            toCartesian( xBottom, yBottom );
        }

        const double pillarHeight = zTop - zBottom;

        for ( size_t corner : { n, n + 4 } )
        {
            if ( pillarHeight == 0.0 )
            {
                x[corner] = xTop;
                y[corner] = yTop;
            }
            else
            {
                x[corner] = xTop + ( xBottom - xTop ) / pillarHeight * ( zTop - z[corner] );
                y[corner] = yTop + ( yBottom - yTop ) / pillarHeight * ( zTop - z[corner] );
            }
        }
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<std::array<float, 3>> RifEgridReader::layerCorners( int layer, const std::array<int, 4>& box, bool bottom )
{
    const auto [i1, i2, j1, j2] = box;

    if ( layer < 0 || layer >= m_dimension[2] ) throw std::invalid_argument( "Invalid layer index" );
    if ( i1 < 0 || j1 < 0 || i1 > i2 || j1 > j2 || i2 >= m_dimension[0] || j2 >= m_dimension[1] )
    {
        throw std::invalid_argument( "Invalid box, i1, i2, j1 or j2 out of range" );
    }

    std::vector<std::array<float, 3>> corners;
    corners.reserve( static_cast<size_t>( i2 - i1 + 1 ) * ( j2 - j1 + 1 ) * 4 );

    std::array<double, 8> x{};
    std::array<double, 8> y{};
    std::array<double, 8> z{};

    const size_t firstCorner = bottom ? 4 : 0;

    for ( int j = j1; j <= j2; j++ )
    {
        for ( int i = i1; i <= i2; i++ )
        {
            cellCorners( { i, j, layer }, x, y, z, false );

            for ( size_t n = firstCorner; n < firstCorner + 4; n++ )
            {
                corners.push_back( { static_cast<float>( x[n] ), static_cast<float>( y[n] ), static_cast<float>( z[n] ) } );
            }
        }
    }

    return corners;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<RifEgridReader::Connection> RifEgridReader::nncConnections( int gridId ) const
{
    auto* init = m_file->initFile();
    if ( !init ) return {};

    auto& file = m_file->file;

    std::vector<Connection> connections;

    const int nnc1Index = arrayIndex( "NNC1" );
    const int nnc2Index = arrayIndex( "NNC2" );
    if ( nnc1Index >= 0 && nnc2Index >= 0 )
    {
        std::vector<int> cells1 = file.get<int>( nnc1Index );
        std::vector<int> cells2 = file.get<int>( nnc2Index );

        if ( !cells1.empty() )
        {
            const bool isDualPorosity = init->hasArray( "LOGIHEAD" ) && init->getInitData<bool>( "LOGIHEAD" ).size() > 14 &&
                                        init->getInitData<bool>( "LOGIHEAD" )[14];

            const auto& intHead = init->getInitData<int>( "INTEHEAD", m_name );

            std::array<int, 3> initDimension   = { intHead.at( 8 ), intHead.at( 9 ), intHead.at( 10 ) };
            int                initActiveCount = intHead.at( 11 );
            if ( isDualPorosity )
            {
                if ( m_name == MAIN_GRID_NAME ) initDimension[2] /= 2;
                initActiveCount /= 2;
            }

            if ( initDimension != m_dimension )
            {
                throw std::runtime_error( "Dimensions of the grid file differ from the dimensions in the INIT file" );
            }

            if ( initActiveCount != matrixActiveCellCount() )
            {
                throw std::runtime_error( "Number of active cells differ, grid file: " + std::to_string( matrixActiveCellCount() ) +
                                          ", INIT file: " + std::to_string( initActiveCount ) );
            }

            const std::vector<float> transmissibilities = init->getInitData<float>( "TRANNNC", m_name );

            if ( transmissibilities.size() != cells1.size() )
            {
                // Some files list more NNCs in the INIT file than in the grid file. Use the cells from the INIT
                // file if the size matches the NNC count in the INIT header.
                size_t headerNncCount = 0;
                if ( init->hasArray( "NNCHEAD" ) )
                {
                    const auto& nncHead = init->getInitData<int>( "NNCHEAD" );
                    if ( !nncHead.empty() ) headerNncCount = nncHead[0];
                }

                if ( headerNncCount != transmissibilities.size() )
                {
                    throw std::runtime_error( "Inconsistent size of TRANNNC in INIT file, NNC1/NNC2: " + std::to_string( cells1.size() ) +
                                              ", TRANNNC: " + std::to_string( transmissibilities.size() ) );
                }

                cells1 = init->getInitData<int>( "NNC1" );
                cells2 = init->getInitData<int>( "NNC2" );
            }

            const size_t count = std::min( { cells1.size(), cells2.size(), transmissibilities.size() } );
            for ( size_t n = 0; n < count; n++ )
            {
                connections.push_back( { gridId, cells1[n], gridId, cells2[n], transmissibilities[n] } );
            }
        }
    }

    // Connections between the main grid and an LGR
    const int nncgIndex = arrayIndex( "NNCG" );
    const int ncclIndex = arrayIndex( "NNCL" );
    if ( nncgIndex >= 0 && ncclIndex >= 0 )
    {
        const std::vector<int> globalCells = file.get<int>( nncgIndex );
        const std::vector<int> localCells  = file.get<int>( ncclIndex );

        if ( !globalCells.empty() )
        {
            const auto& transmissibilities = init->getInitData<float>( "TRANGL", m_name );

            if ( transmissibilities.size() != globalCells.size() || localCells.size() != globalCells.size() )
            {
                throw std::runtime_error( "Inconsistent size of TRANGL in INIT file, NNCG/NNCL: " + std::to_string( globalCells.size() ) +
                                          ", TRANGL: " + std::to_string( transmissibilities.size() ) );
            }

            for ( size_t n = 0; n < globalCells.size(); n++ )
            {
                connections.push_back( { 0, globalCells[n], gridId, localCells[n], transmissibilities[n] } );
            }
        }
    }

    return connections;
}

//--------------------------------------------------------------------------------------------------
/// Returns -1 if the grid has no array with the given name
//--------------------------------------------------------------------------------------------------
int RifEgridReader::arrayIndex( const std::string& arrayName ) const
{
    const auto section = m_file->sections.find( m_name );
    if ( section == m_file->sections.end() ) return -1;

    const auto it = section->second.find( arrayName );
    return it != section->second.end() ? it->second : -1;
}
