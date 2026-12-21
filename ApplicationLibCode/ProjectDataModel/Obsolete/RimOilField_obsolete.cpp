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

#include "RimOilField_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimCompletionTemplateCollection.h"
#include "RimEclipseView.h"
#include "RimEclipseViewCollection.h"
#include "RimFractureTemplateCollection.h"
#include "RimGenericViewCollection.h"
#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimOilField, RimOilField_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimOilField_obsolete::RimOilField_obsolete( RimOilField& owner )
    : caf::PdmObsoleteFields<RimOilField>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_fractureTemplateCollection, "FractureDefinitionCollection" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_eclipseViewCollection, "EclipseViewCollection" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimOilField_obsolete::restructure( RimOilField& owner )
{
    RimFractureTemplateCollection* fractureTemplateCollection = m_fractureTemplateCollection();
    if ( fractureTemplateCollection && !fractureTemplateCollection->fractureTemplates().empty() )
    {
        m_fractureTemplateCollection.removeChild( fractureTemplateCollection );
        owner.completionTemplateCollection->setFractureTemplateCollection( fractureTemplateCollection );
    }

    // genericViewCollection replaced the Eclipse view collection in project files newer than version 2026.09.0.
    // The read context is not available here, so the version of the current project is used.
    RimEclipseViewCollection* obsoleteViewCollection = m_eclipseViewCollection();
    if ( obsoleteViewCollection && RimObsoleteTools::isFileVersionEqualOrOlderThan( caf::PdmReadContext(), "2026.09.0" ) )
    {
        for ( RimEclipseView* view : obsoleteViewCollection->views() )
        {
            obsoleteViewCollection->removeView( view );
            owner.genericViewCollection->addView( view );
        }
    }
}
