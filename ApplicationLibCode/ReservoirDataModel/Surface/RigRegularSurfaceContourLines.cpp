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

#include "RigRegularSurfaceContourLines.h"

#include "cafContourLines.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RigRegularSurfaceContourLines::isUndefined( double value )
{
    // 9999900 is the undefined value of the irap formats
    return !std::isfinite( value ) || value >= 9999900.0;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
cvf::Vec2d RigRegularSurfaceContourLines::nodePosition( const RigRegularSurfaceData& grid, double i, double j )
{
    const double angle = grid.rotation * std::numbers::pi / 180.0;
    const double dx    = grid.incrementX * i;
    const double dy    = grid.incrementY * j;

    return cvf::Vec2d( grid.originX + dx * std::cos( angle ) - dy * std::sin( angle ),
                       grid.originY + dx * std::sin( angle ) + dy * std::cos( angle ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<RigRegularSurfaceContourLines::ContourLevel> RigRegularSurfaceContourLines::create( const RigRegularSurfaceData& grid,
                                                                                                const std::vector<double>&  nodeValues,
                                                                                                const std::vector<double>&  levels,
                                                                                                const std::vector<double>&  nodeElevations )
{
    if ( levels.empty() || grid.nx < 2 || grid.ny < 2 ) return {};

    const size_t nodeCount = static_cast<size_t>( grid.nx ) * static_cast<size_t>( grid.ny );
    if ( nodeValues.size() != nodeCount ) return {};
    if ( !nodeElevations.empty() && nodeElevations.size() != nodeCount ) return {};
    if ( grid.incrementX <= 0.0 || grid.incrementY <= 0.0 ) return {};

    // The contouring works in the unrotated grid frame
    std::vector<double> xPositions( grid.nx );
    std::vector<double> yPositions( grid.ny );
    for ( int i = 0; i < grid.nx; i++ )
        xPositions[i] = i * grid.incrementX;
    for ( int j = 0; j < grid.ny; j++ )
        yPositions[j] = j * grid.incrementY;

    // Undefined nodes are placed below every level by the contouring when marked with infinity
    std::vector<double> values( nodeValues.size() );
    for ( size_t n = 0; n < nodeValues.size(); n++ )
    {
        values[n] = isUndefined( nodeValues[n] ) ? -std::numeric_limits<double>::infinity() : nodeValues[n];
    }

    std::vector<double> sortedLevels = levels;
    std::sort( sortedLevels.begin(), sortedLevels.end() );

    const std::vector<caf::ContourLines::ListOfLineSegments> segmentsPerLevel =
        caf::ContourLines::create( values, xPositions, yPositions, sortedLevels );

    const double angle    = grid.rotation * std::numbers::pi / 180.0;
    const double cosAngle = std::cos( angle );
    const double sinAngle = std::sin( angle );

    auto toDomain = [&]( double x, double y, double z )
    { return cvf::Vec3d( grid.originX + x * cosAngle - y * sinAngle, grid.originY + x * sinAngle + y * cosAngle, z ); };

    // A contour is only kept inside cells where all four nodes are defined. The contouring places undefined
    // nodes far below every level, which would otherwise draw a line hugging each hole and the outline of the data.
    auto isDefined = [&]( int i, int j ) { return !isUndefined( nodeValues[static_cast<size_t>( j ) * grid.nx + i] ); };

    std::vector<ContourLevel> result;
    for ( size_t k = 0; k < segmentsPerLevel.size(); k++ )
    {
        ContourLevel level;
        level.value = sortedLevels[k];
        level.segments.reserve( segmentsPerLevel[k].size() );
        for ( const auto& [p1, p2] : segmentsPerLevel[k] )
        {
            const double midX = 0.5 * ( p1.x() + p2.x() ) / grid.incrementX;
            const double midY = 0.5 * ( p1.y() + p2.y() ) / grid.incrementY;
            const int    i    = std::clamp( static_cast<int>( std::floor( midX ) ), 0, grid.nx - 2 );
            const int    j    = std::clamp( static_cast<int>( std::floor( midY ) ), 0, grid.ny - 2 );

            if ( !isDefined( i, j ) || !isDefined( i + 1, j ) || !isDefined( i, j + 1 ) || !isDefined( i + 1, j + 1 ) ) continue;

            auto elevationAt = [&]( const cvf::Vec3d& p )
            {
                if ( nodeElevations.empty() ) return 0.0;

                const double u  = std::clamp( p.x() / grid.incrementX - i, 0.0, 1.0 );
                const double v  = std::clamp( p.y() / grid.incrementY - j, 0.0, 1.0 );
                const size_t n0 = static_cast<size_t>( j ) * grid.nx + i;
                const size_t n2 = n0 + grid.nx;

                const double bottom = nodeElevations[n0] * ( 1.0 - u ) + nodeElevations[n0 + 1] * u;
                const double top    = nodeElevations[n2] * ( 1.0 - u ) + nodeElevations[n2 + 1] * u;
                return bottom * ( 1.0 - v ) + top * v;
            };

            level.segments.emplace_back( toDomain( p1.x(), p1.y(), elevationAt( p1 ) ), toDomain( p2.x(), p2.y(), elevationAt( p2 ) ) );
        }
        result.push_back( std::move( level ) );
    }

    return result;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<double> RigRegularSurfaceContourLines::niceLevels( const std::vector<double>& nodeValues, int targetCount )
{
    double minValue = std::numeric_limits<double>::max();
    double maxValue = -std::numeric_limits<double>::max();
    for ( double value : nodeValues )
    {
        if ( isUndefined( value ) ) continue;
        minValue = std::min( minValue, value );
        maxValue = std::max( maxValue, value );
    }

    if ( targetCount < 1 || minValue >= maxValue ) return {};

    const double rawStep   = ( maxValue - minValue ) / targetCount;
    const double magnitude = std::pow( 10.0, std::floor( std::log10( rawStep ) ) );
    const double residual  = rawStep / magnitude;

    double step = 10.0 * magnitude;
    if ( residual <= 1.0 )
        step = magnitude;
    else if ( residual <= 2.0 )
        step = 2.0 * magnitude;
    else if ( residual <= 5.0 )
        step = 5.0 * magnitude;

    std::vector<double> levels;
    for ( double level = std::ceil( minValue / step ) * step; level <= maxValue; level += step )
    {
        levels.push_back( level );
    }

    return levels;
}
