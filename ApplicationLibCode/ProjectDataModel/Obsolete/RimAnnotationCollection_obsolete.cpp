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

#include "RimAnnotationCollection_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimAnnotationGroupCollection.h"
#include "RimAnnotationLineAppearance.h"
#include "RimPolylineTarget.h"
#include "RimPolylinesFromFileAnnotation.h"
#include "RimTools.h"
#include "RimUserDefinedPolylinesAnnotation.h"

#include "Polygons/RimPolygon.h"
#include "Polygons/RimPolygonCollection.h"
#include "Polygons/RimPolygonFile.h"

RIA_PDM_RegisterObsoleteFields( RimAnnotationCollection, RimAnnotationCollection_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimAnnotationCollection_obsolete::RimAnnotationCollection_obsolete( RimAnnotationCollection& owner )
    : caf::PdmObsoleteFields<RimAnnotationCollection>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_userDefinedPolylineAnnotations, "UserDefinedPolylineAnnotations" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_polylineFromFileAnnotations, "PolylineFromFileAnnotations" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimAnnotationCollection_obsolete::propagate( RimAnnotationCollection& owner, const caf::PdmReadContext& context )
{
    auto polycoll = RimTools::polygonCollection();
    if ( !polycoll ) return;

    if ( m_userDefinedPolylineAnnotations() )
    {
        for ( auto oldPolyObj : m_userDefinedPolylineAnnotations()->annotations() )
        {
            auto oldPoly = dynamic_cast<RimUserDefinedPolylinesAnnotation*>( oldPolyObj );
            if ( oldPoly == nullptr ) continue;

            RimPolygon* newPoly = new RimPolygon();
            newPoly->setName( oldPoly->uiName() );
            newPoly->setIsClosed( oldPoly->closePolyline() );

            std::vector<cvf::Vec3d> points;

            for ( auto target : oldPoly->activeTargets() )
            {
                points.push_back( target->targetPointXYZ() );
            }

            newPoly->setPointsInDomainCoords( points );
            newPoly->setColor( oldPoly->appearance()->color() );

            polycoll->addUserDefinedPolygon( newPoly );
        }
    }

    if ( m_polylineFromFileAnnotations() )
    {
        for ( auto oldPolyObj : m_polylineFromFileAnnotations()->annotations() )
        {
            auto oldPoly = dynamic_cast<RimPolylinesFromFileAnnotation*>( oldPolyObj );
            if ( oldPoly == nullptr ) continue;

            RimPolygonFile* newPoly = new RimPolygonFile();
            newPoly->setCollectionName( oldPoly->uiName() );

            newPoly->setFileName( oldPoly->fileName() );

            polycoll->addPolygonFile( newPoly );
        }
    }
}
