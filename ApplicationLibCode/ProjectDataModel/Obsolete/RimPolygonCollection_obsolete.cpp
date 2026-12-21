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

#include "RimPolygonCollection_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "Polygons/RimPolygonFile.h"

#include <vector>

RIA_PDM_RegisterObsoleteFields( RimPolygonCollection, RimPolygonCollection_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimPolygonCollection_obsolete::RimPolygonCollection_obsolete( RimPolygonCollection& owner )
    : caf::PdmObsoleteFields<RimPolygonCollection>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_polygonFiles, "PolygonFiles" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimPolygonCollection_obsolete::restructure( RimPolygonCollection& owner )
{
    // The files are of a derived type, so they can not be moved with takeChild
    std::vector<RimPolygonFile*> files = m_polygonFiles.childrenByType();
    m_polygonFiles.clearWithoutDelete();

    for ( auto* file : files )
    {
        owner.m_subCollections.push_back( file );
    }
}
