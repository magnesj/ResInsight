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

#pragma once

#include "Surface/RigRegularSurfaceData.h"

#include "cvfVector2.h"
#include "cvfVector3.h"

#include <utility>
#include <vector>

//==================================================================================================
///
/// Contour lines of a scalar defined on the nodes of a regular surface grid.
///
/// The lines are found in the unrotated grid frame and then rotated and translated to domain
/// coordinates. The line segments are returned unordered, with z set to zero. Lines that run into the
/// edge of the grid or into undefined nodes are left open.
///
//==================================================================================================
class RigRegularSurfaceContourLines
{
public:
    using LineSegment = std::pair<cvf::Vec3d, cvf::Vec3d>;

    struct ContourLevel
    {
        double                   value = 0.0;
        std::vector<LineSegment> segments;
    };

    // nodeValues is indexed by j * nx + i. Non-finite values and the irap undefined value mark undefined nodes.
    // Contours are dropped in cells with an undefined node. When nodeElevations is given (same indexing) the z of the
    // segments is interpolated from it, otherwise z is zero.
    static std::vector<ContourLevel> create( const RigRegularSurfaceData& grid,
                                             const std::vector<double>&   nodeValues,
                                             const std::vector<double>&   levels,
                                             const std::vector<double>&   nodeElevations = {} );

    // Evenly spaced levels at "nice" intervals (1, 2, 5 times a power of ten) inside the range of the defined values,
    // aiming for targetCount levels. Empty when there are no defined values or they are all equal.
    static std::vector<double> niceLevels( const std::vector<double>& nodeValues, int targetCount );

    static bool isUndefined( double value );

    // Domain xy position of node (i, j). Fractional indices give positions between nodes.
    static cvf::Vec2d nodePosition( const RigRegularSurfaceData& grid, double i, double j );
};
