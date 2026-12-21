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

#include "RimEclipseCase_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "ContourMap/RimContourMapInViewCollection.h"
#include "ContourMap/RimEclipseContourMapView.h"
#include "ContourMap/RimEclipseContourMapViewCollection.h"
#include "RimEclipseView.h"
#include "RimEclipseViewCollection.h"
#include "RimWellTargetMapping.h"

#include "cafAssert.h"

RIA_PDM_RegisterObsoleteFields( RimEclipseCase, RimEclipseCase_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEclipseCase_obsolete::RimEclipseCase_obsolete( RimEclipseCase& owner )
    : caf::PdmObsoleteFields<RimEclipseCase>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_reservoirViews, "ReservoirViews" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_contourMapCollection, "ContourMaps" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellTargetMappings, "WellTargetMappings" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEclipseCase_obsolete::restructure( RimEclipseCase& owner )
{
    // Move views to view collection.
    if ( RimEclipseViewCollection* viewColl = owner.viewCollection() )
    {
        for ( RimEclipseView* riv : m_reservoirViews.childrenByType() )
        {
            CAF_ASSERT( riv );
            riv->setEclipseCase( &owner );
            m_reservoirViews.removeChild( riv );
            viewColl->addView( riv );
        }
    }
    m_reservoirViews.clearWithoutDelete();

    // Move contour maps
    auto mapViewColl = owner.contourMapCollection();
    if ( m_contourMapCollection() && mapViewColl )
    {
        for ( RimEclipseContourMapView* contourMap : m_contourMapCollection->views() )
        {
            contourMap->setEclipseCase( &owner );
            m_contourMapCollection->removeChild( contourMap );
            mapViewColl->addItem( contourMap );
            m_hasMovedContourMaps = true;
        }

        m_contourMapCollection->clearWithoutDelete();
    }

    // Move case-level well target mappings into the Data Analytics collection.
    for ( RimWellTargetMapping* wellTargetMapping : m_wellTargetMappings.childrenByType() )
    {
        m_wellTargetMappings.removeChild( wellTargetMapping );
        owner.addWellTargetMapping( wellTargetMapping );
    }
    m_wellTargetMappings.clearWithoutDelete();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEclipseCase_obsolete::propagate( RimEclipseCase& owner, const caf::PdmReadContext& context )
{
    // The views are updated when the contour maps are added to the collection
    if ( m_hasMovedContourMaps ) RimContourMapInViewCollection::updateViewTreeItemsInAllViews();
}
