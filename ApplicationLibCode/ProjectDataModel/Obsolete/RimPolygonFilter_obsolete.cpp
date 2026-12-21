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

#include "RimPolygonFilter_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimPolylineTarget.h"

#include "Polygons/RimPolygon.h"

#include <vector>

RIA_PDM_RegisterObsoleteFields( RimPolygonFilter, RimPolygonFilter_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimPolygonFilter_obsolete::RimPolygonFilter_obsolete( RimPolygonFilter& owner )
    : caf::PdmObsoleteFields<RimPolygonFilter>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_targets, "Targets" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimPolygonFilter_obsolete::propagate( RimPolygonFilter& owner, const caf::PdmReadContext& context )
{
    // Move existing polygons to global polygon
    if ( m_targets.empty() ) return;

    std::vector<cvf::Vec3d> points;
    for ( const auto& target : m_targets )
    {
        points.push_back( target->targetPointXYZ() );
    }

    owner.m_internalPolygon->setPointsInDomainCoords( points );
}
