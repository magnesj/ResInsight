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

#include "RimStimPlanFractureTemplate_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

RIA_PDM_RegisterObsoleteFields( RimStimPlanFractureTemplate, RimStimPlanFractureTemplate_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimStimPlanFractureTemplate_obsolete::RimStimPlanFractureTemplate_obsolete( RimStimPlanFractureTemplate& owner )
    : caf::PdmObsoleteFields<RimStimPlanFractureTemplate>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_showStimPlanMesh, "ShowStimPlanMesh", true );
}
