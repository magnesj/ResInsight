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

#include "cvfVector2.h"

//==================================================================================================
///
/// The regular grid of a surface: nx * ny nodes, stored with node index j * nx + i. The grid is
/// rotated counter clockwise by rotation degrees around its origin.
///
//==================================================================================================
struct RigRegularSurfaceData
{
    int    nx;
    int    ny;
    double originX;
    double originY;
    double incrementX;
    double incrementY;
    double rotation;
};
