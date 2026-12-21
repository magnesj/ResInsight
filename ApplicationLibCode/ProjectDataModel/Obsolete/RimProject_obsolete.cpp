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

#include "RimProject_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimEclipseCase.h"
#include "RimEclipseCaseCollection.h"
#include "RimIdenticalGridCaseGroup.h"
#include "RimOilField.h"

RIA_PDM_RegisterObsoleteFields( RimProject, RimProject_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimProject_obsolete::RimProject_obsolete( RimProject& owner )
    : caf::PdmObsoleteFields<RimProject>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_cases, "Reservoirs" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_caseGroups, "CaseGroups" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimProject_obsolete::restructure( RimProject& owner )
{
    // The project is not yet completed by updatesAfterProjectFileIsRead(), so make sure there is an oil field
    if ( owner.oilFields.empty() )
    {
        owner.oilFields.push_back( new RimOilField );
    }

    RimOilField* oilField = owner.activeOilField();
    if ( !oilField || !oilField->analysisModels() ) return;

    takeChild( m_caseGroups, oilField->analysisModels()->caseGroups );
    takeChild( m_cases, oilField->analysisModels()->cases );
}
