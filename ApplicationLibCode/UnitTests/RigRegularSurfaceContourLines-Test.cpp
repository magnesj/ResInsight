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
//  See the GNU General Public License at <http://www.gnu.org/licenses/gpl.html>
//  for more details.
//
/////////////////////////////////////////////////////////////////////////////////

#include "gtest/gtest.h"

#include "Surface/RigRegularSurfaceContourLines.h"

#include <cmath>
#include <limits>

namespace
{
std::vector<double> valuesFromFunction( const RigRegularSurfaceData& grid, double ( *f )( int, int ) )
{
    std::vector<double> values;
    for ( int j = 0; j < grid.ny; j++ )
        for ( int i = 0; i < grid.nx; i++ )
            values.push_back( f( i, j ) );
    return values;
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, TiltedPlane )
{
    // Value equals x, so the contour at 2.5 is the line x = 2.5 * incrementX
    RigRegularSurfaceData grid{ 6, 5, 100.0, 200.0, 10.0, 20.0, 0.0 };
    auto                  values = valuesFromFunction( grid, []( int i, int ) { return static_cast<double>( i ); } );

    auto result = RigRegularSurfaceContourLines::create( grid, values, { 2.5 } );
    ASSERT_EQ( 1u, result.size() );

    // The line crosses all four cells, possibly split in more than one segment per cell
    double length = 0.0;
    for ( const auto& [p1, p2] : result[0].segments )
    {
        EXPECT_NEAR( 125.0, p1.x(), 1e-9 );
        EXPECT_NEAR( 125.0, p2.x(), 1e-9 );
        length += ( p2 - p1 ).length();
    }
    EXPECT_NEAR( 80.0, length, 1e-9 );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, RotatedGrid )
{
    // A 90 degree rotation maps the grid x axis to the domain y axis
    RigRegularSurfaceData grid{ 6, 5, 100.0, 200.0, 10.0, 10.0, 90.0 };
    auto                  values = valuesFromFunction( grid, []( int i, int ) { return static_cast<double>( i ); } );

    auto result = RigRegularSurfaceContourLines::create( grid, values, { 2.5 } );
    ASSERT_EQ( 1u, result.size() );

    double length = 0.0;
    for ( const auto& [p1, p2] : result[0].segments )
    {
        EXPECT_NEAR( 225.0, p1.y(), 1e-9 );
        EXPECT_NEAR( 225.0, p2.y(), 1e-9 );
        length += ( p2 - p1 ).length();
    }
    EXPECT_NEAR( 40.0, length, 1e-9 );

    auto node = RigRegularSurfaceContourLines::nodePosition( grid, 2, 1 );
    EXPECT_NEAR( 90.0, node.x(), 1e-9 );
    EXPECT_NEAR( 220.0, node.y(), 1e-9 );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, UndefinedNodesAreSkipped )
{
    RigRegularSurfaceData grid{ 6, 5, 0.0, 0.0, 1.0, 1.0, 0.0 };
    auto                  values = valuesFromFunction( grid, []( int i, int ) { return static_cast<double>( i ); } );

    // Undefine every node in the two last rows
    for ( int j = 3; j < 5; j++ )
        for ( int i = 0; i < 6; i++ )
            values[j * 6 + i] = std::numeric_limits<double>::quiet_NaN();

    auto result = RigRegularSurfaceContourLines::create( grid, values, { 2.5 } );
    ASSERT_EQ( 1u, result.size() );
    ASSERT_FALSE( result[0].segments.empty() );

    for ( const auto& [p1, p2] : result[0].segments )
    {
        EXPECT_NEAR( 2.5, p1.x(), 1e-9 );
        EXPECT_LE( p1.y(), 2.0 + 1e-9 );
        EXPECT_LE( p2.y(), 2.0 + 1e-9 );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, LevelOutsideRangeGivesNoLines )
{
    RigRegularSurfaceData grid{ 6, 5, 0.0, 0.0, 1.0, 1.0, 0.0 };
    auto                  values = valuesFromFunction( grid, []( int i, int ) { return static_cast<double>( i ); } );

    auto result = RigRegularSurfaceContourLines::create( grid, values, { 100.0 } );
    ASSERT_EQ( 1u, result.size() );
    EXPECT_TRUE( result[0].segments.empty() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, ElevationIsInterpolated )
{
    RigRegularSurfaceData grid{ 6, 5, 0.0, 0.0, 1.0, 1.0, 0.0 };
    auto                  values = valuesFromFunction( grid, []( int i, int ) { return static_cast<double>( i ); } );

    // Elevation is twice the value, so on the contour at 2.5 it is 5
    std::vector<double> elevations;
    for ( double value : values )
        elevations.push_back( 2.0 * value );

    auto result = RigRegularSurfaceContourLines::create( grid, values, { 2.5 }, elevations );
    ASSERT_EQ( 1u, result.size() );
    ASSERT_FALSE( result[0].segments.empty() );

    for ( const auto& [p1, p2] : result[0].segments )
    {
        EXPECT_NEAR( 5.0, p1.z(), 1e-9 );
        EXPECT_NEAR( 5.0, p2.z(), 1e-9 );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RigRegularSurfaceContourLines, NiceLevels )
{
    auto levels = RigRegularSurfaceContourLines::niceLevels( { 1503.0, 1700.0, 1950.0, std::numeric_limits<double>::quiet_NaN() }, 10 );
    ASSERT_FALSE( levels.empty() );
    EXPECT_NEAR( 1550.0, levels.front(), 1e-9 );
    EXPECT_NEAR( 50.0, levels[1] - levels[0], 1e-9 );
    EXPECT_LE( levels.back(), 1950.0 );

    EXPECT_TRUE( RigRegularSurfaceContourLines::niceLevels( { 5.0, 5.0 }, 10 ).empty() );
}
