#include "gtest/gtest.h"

#include "RifEclipseGrid.h"

#include "opm/io/eclipse/EclOutput.hpp"

#include <QTemporaryDir>

#include <string>
#include <vector>

namespace
{
//--------------------------------------------------------------------------------------------------
/// COORD for a grid of unit cells with vertical pillars between depth 0 and 1
//--------------------------------------------------------------------------------------------------
std::vector<float> unitCoord( int nx, int ny )
{
    std::vector<float> coord;
    for ( int j = 0; j <= ny; j++ )
    {
        for ( int i = 0; i <= nx; i++ )
        {
            const float x = static_cast<float>( i );
            const float y = static_cast<float>( j );
            coord.insert( coord.end(), { x, y, 0.0f, x, y, 1.0f } );
        }
    }
    return coord;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<float> unitZcorn( int nx, int ny )
{
    std::vector<float> zcorn( static_cast<size_t>( nx ) * ny * 4, 0.0f );
    zcorn.resize( zcorn.size() * 2, 1.0f );
    return zcorn;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<int> gridHead( int nx, int ny, int nz, bool radial = false )
{
    std::vector<int> values( 100, 0 );
    values[1]  = nx;
    values[2]  = ny;
    values[3]  = nz;
    values[24] = 1;
    values[26] = radial ? 1 : 0;
    return values;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<int> intHead( int nx, int ny, int nz, int activeCount )
{
    std::vector<int> values( 100, 0 );
    values[8]  = nx;
    values[9]  = ny;
    values[10] = nz;
    values[11] = activeCount;
    return values;
}

//--------------------------------------------------------------------------------------------------
/// A 2x2x1 main grid with one 1x1x1 LGR in the last cell, with NNCs in the main grid and from the
/// main grid to the LGR
//--------------------------------------------------------------------------------------------------
void writeLgrGridFile( const std::string& filePath )
{
    Opm::EclIO::EclOutput file( filePath, false );

    std::vector<int> fileHead( 100, 0 );
    file.write( "FILEHEAD", fileHead );
    file.write( "GRIDHEAD", gridHead( 2, 2, 1 ) );
    file.write( "COORD", unitCoord( 2, 2 ) );
    file.write( "ZCORN", unitZcorn( 2, 2 ) );
    file.write( "ACTNUM", std::vector<int>{ 1, 1, 0, 1 } );
    file.write( "ENDGRID", std::vector<int>{} );

    file.write( "LGR", std::vector<std::string>{ "LGR1" } );
    file.write( "LGRPARNT", std::vector<std::string>{ "" } );
    file.write( "GRIDHEAD", gridHead( 1, 1, 1 ) );
    file.write( "COORD", unitCoord( 1, 1 ) );
    file.write( "ZCORN", unitZcorn( 1, 1 ) );
    file.write( "HOSTNUM", std::vector<int>{ 4 } );
    file.write( "ENDGRID", std::vector<int>{} );
    file.write( "ENDLGR", std::vector<int>{} );

    file.write( "NNCHEAD", std::vector<int>{ 1, 0 } );
    file.write( "NNC1", std::vector<int>{ 1 } );
    file.write( "NNC2", std::vector<int>{ 4 } );

    file.write( "NNCHEAD", std::vector<int>{ 1, 1 } );
    file.write( "NNCL", std::vector<int>{ 1 } );
    file.write( "NNCG", std::vector<int>{ 2 } );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void writeLgrInitFile( const std::string& filePath, const std::vector<float>& mainGridTransmissibilities )
{
    Opm::EclIO::EclOutput file( filePath, false );

    file.write( "INTEHEAD", intHead( 2, 2, 1, 3 ) );
    file.write( "LOGIHEAD", std::vector<bool>( 20, false ) );
    file.write( "NNCHEAD", std::vector<int>{ 1, 0 } );
    file.write( "TRANNNC", mainGridTransmissibilities );

    file.write( "LGR", std::vector<std::string>{ "LGR1" } );
    file.write( "INTEHEAD", intHead( 1, 1, 1, 1 ) );
    file.write( "TRANGL", std::vector<float>{ 7.0f } );
    file.write( "LGRSGONE", std::vector<int>{} );
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RifEclipseGridTest, GeometryAndDualPorosityActiveCells )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );
    const std::string filePath = tempDir.filePath( "CASE.EGRID" ).toStdString();

    {
        Opm::EclIO::EclOutput file( filePath, false );

        std::vector<int> fileHead( 100, 0 );
        fileHead[5] = 1; // dual porosity
        file.write( "FILEHEAD", fileHead );
        file.write( "MAPUNITS", std::vector<std::string>{ "FEET" } );
        file.write( "MAPAXES", std::vector<float>{ 0.0f, 100.0f, 0.0f, 0.0f, 100.0f, 0.0f } );
        file.write( "GRIDUNIT", std::vector<std::string>{ "METRES", "" } );
        file.write( "GRIDHEAD", gridHead( 2, 2, 1 ) );
        file.write( "COORD", unitCoord( 2, 2 ) );
        file.write( "ZCORN", unitZcorn( 2, 2 ) );
        file.write( "ACTNUM", std::vector<int>{ 1, 2, 3, 0 } );
        file.write( "ENDGRID", std::vector<int>{} );
    }

    RifEclipseGrid grid{ filePath };

    EXPECT_EQ( ( std::array<int, 3>{ 2, 2, 1 } ), grid.dimension() );
    EXPECT_EQ( 4, grid.cellCount() );
    EXPECT_EQ( 1, grid.porosityMode() );
    EXPECT_EQ( "METRES", grid.gridUnit() );
    EXPECT_EQ( "FEET", grid.mapUnits() );
    ASSERT_TRUE( grid.mapAxes().has_value() );
    EXPECT_NEAR( 30.48, ( *grid.mapAxes() )[1], 1.0e-9 );
    EXPECT_TRUE( grid.lgrNames().empty() );
    EXPECT_TRUE( grid.hostCellIndices().empty() );
    EXPECT_TRUE( grid.hasArray( "ACTNUM" ) );
    EXPECT_FALSE( grid.hasArray( "NNA1" ) );

    EXPECT_EQ( 3, grid.activeCellCount() );
    EXPECT_EQ( 2, grid.matrixActiveCellCount() );
    EXPECT_EQ( 2, grid.fractureActiveCellCount() );
    EXPECT_TRUE( grid.isMatrixActive( 0 ) && !grid.isFractureActive( 0 ) );
    EXPECT_TRUE( !grid.isMatrixActive( 1 ) && grid.isFractureActive( 1 ) );
    EXPECT_FALSE( grid.isActive( 3 ) );

    std::array<double, 8> x{};
    std::array<double, 8> y{};
    std::array<double, 8> z{};
    grid.cellCorners( 3, x, y, z );

    EXPECT_EQ( ( std::array<double, 8>{ 1, 2, 1, 2, 1, 2, 1, 2 } ), x );
    EXPECT_EQ( ( std::array<double, 8>{ 1, 1, 2, 2, 1, 1, 2, 2 } ), y );
    EXPECT_EQ( ( std::array<double, 8>{ 0, 0, 0, 0, 1, 1, 1, 1 } ), z );

    const auto corners = grid.layerCorners( 0, { 1, 1, 0, 1 }, true );
    ASSERT_EQ( 8u, corners.size() );
    EXPECT_EQ( ( std::array<float, 3>{ 1.0f, 0.0f, 1.0f } ), corners.front() );
    EXPECT_ANY_THROW( grid.layerCorners( 1, { 0, 0, 0, 0 }, true ) );
    EXPECT_ANY_THROW( grid.layerCorners( 0, { 0, 2, 0, 0 }, true ) );

    grid.setActiveCells( { 0, 0, 0, 3 } );
    EXPECT_EQ( 1, grid.activeCellCount() );
    EXPECT_EQ( 1, grid.matrixActiveCellCount() );
    EXPECT_EQ( 1, grid.fractureActiveCellCount() );

    // No INIT file
    EXPECT_TRUE( grid.nncConnections( 0 ).empty() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RifEclipseGridTest, RadialGrid )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );
    const std::string filePath = tempDir.filePath( "RADIAL.EGRID" ).toStdString();

    {
        Opm::EclIO::EclOutput file( filePath, false );

        // Pillars given as radius and angle in degrees
        std::vector<float> coord = { 1, 0, 0, 1, 0, 1, 2, 0, 0, 2, 0, 1, 1, 90, 0, 1, 90, 1, 2, 90, 0, 2, 90, 1 };

        file.write( "GRIDHEAD", gridHead( 1, 1, 1, true ) );
        file.write( "COORD", coord );
        file.write( "ZCORN", unitZcorn( 1, 1 ) );
        file.write( "ENDGRID", std::vector<int>{} );
    }

    RifEclipseGrid grid{ filePath };
    EXPECT_TRUE( grid.isRadial() );
    EXPECT_EQ( -1, grid.porosityMode() );
    EXPECT_EQ( 1, grid.matrixActiveCellCount() );
    EXPECT_EQ( 0, grid.fractureActiveCellCount() );

    std::array<double, 8> x{};
    std::array<double, 8> y{};
    std::array<double, 8> z{};
    grid.cellCorners( 0, x, y, z );

    EXPECT_NEAR( 2.0, x[1], 1e-6 );
    EXPECT_NEAR( 0.0, y[1], 1e-6 );
    EXPECT_NEAR( 0.0, x[3], 1e-6 );
    EXPECT_NEAR( 2.0, y[3], 1e-6 );

    grid.cellCorners( { 0, 0, 0 }, x, y, z, false );
    EXPECT_DOUBLE_EQ( 2.0, x[3] );
    EXPECT_DOUBLE_EQ( 90.0, y[3] );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RifEclipseGridTest, LocalGridAndNncs )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );
    const std::string gridFilePath = tempDir.filePath( "CASE.EGRID" ).toStdString();

    writeLgrGridFile( gridFilePath );
    writeLgrInitFile( tempDir.filePath( "CASE.INIT" ).toStdString(), { 5.0f } );

    RifEclipseGrid mainGrid{ gridFilePath };
    ASSERT_EQ( std::vector<std::string>{ "LGR1" }, mainGrid.lgrNames() );
    ASSERT_EQ( std::vector<std::string>{ "" }, mainGrid.lgrParentNames() );
    EXPECT_EQ( 3, mainGrid.matrixActiveCellCount() );

    RifEclipseGrid lgr = mainGrid.localGrid( "LGR1" );
    EXPECT_EQ( ( std::array<int, 3>{ 1, 1, 1 } ), lgr.dimension() );
    EXPECT_EQ( std::vector<int>{ 3 }, lgr.hostCellIndices() );
    EXPECT_EQ( 1, lgr.matrixActiveCellCount() );
    EXPECT_ANY_THROW( mainGrid.localGrid( "UNKNOWN" ) );

    const auto mainConnections = mainGrid.nncConnections( 0 );
    ASSERT_EQ( 1u, mainConnections.size() );
    EXPECT_EQ( 0, mainConnections[0].grid1Id );
    EXPECT_EQ( 1, mainConnections[0].grid1CellNumber );
    EXPECT_EQ( 0, mainConnections[0].grid2Id );
    EXPECT_EQ( 4, mainConnections[0].grid2CellNumber );
    EXPECT_FLOAT_EQ( 5.0f, mainConnections[0].transmissibility );

    const auto lgrConnections = lgr.nncConnections( 1 );
    ASSERT_EQ( 1u, lgrConnections.size() );
    EXPECT_EQ( 0, lgrConnections[0].grid1Id );
    EXPECT_EQ( 2, lgrConnections[0].grid1CellNumber );
    EXPECT_EQ( 1, lgrConnections[0].grid2Id );
    EXPECT_EQ( 1, lgrConnections[0].grid2CellNumber );
    EXPECT_FLOAT_EQ( 7.0f, lgrConnections[0].transmissibility );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RifEclipseGridTest, InconsistentNncTransmissibilitiesThrows )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );
    const std::string gridFilePath = tempDir.filePath( "CASE.EGRID" ).toStdString();

    writeLgrGridFile( gridFilePath );
    writeLgrInitFile( tempDir.filePath( "CASE.INIT" ).toStdString(), { 5.0f, 6.0f } );

    RifEclipseGrid mainGrid{ gridFilePath };
    EXPECT_ANY_THROW( mainGrid.nncConnections( 0 ) );
}
