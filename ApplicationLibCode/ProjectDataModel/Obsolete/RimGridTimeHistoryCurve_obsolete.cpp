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

#include "RimGridTimeHistoryCurve_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimEclipseGeometrySelectionItem.h"
#include "RimGeoMechGeometrySelectionItem.h"

RIA_PDM_RegisterObsoleteFields( RimGridTimeHistoryCurve, RimGridTimeHistoryCurve_obsolete, "2025.03" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimGridTimeHistoryCurve_obsolete::RimGridTimeHistoryCurve_obsolete( RimGridTimeHistoryCurve& owner )
    : caf::PdmObsoleteFields<RimGridTimeHistoryCurve>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_geometrySelectionItem, "GeometrySelectionItem" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimGridTimeHistoryCurve_obsolete::propagate( RimGridTimeHistoryCurve& owner, const caf::PdmReadContext& context )
{
    RimGeometrySelectionItem_OBSOLETE* obj = m_geometrySelectionItem();
    if ( auto eclipseObject = dynamic_cast<RimEclipseGeometrySelectionItem*>( obj ) )
    {
        owner.m_eclipseDataSource->setFromSelectionItem( eclipseObject );
    }
    else if ( auto geoMechObject = dynamic_cast<RimGeoMechGeometrySelectionItem*>( obj ) )
    {
        owner.m_geoMechDataSource->setFromSelectionItem( geoMechObject );
    }
}
