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

#include "RimWellPathCompletions_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"
#include "RimWellPath.h"

RIA_PDM_RegisterObsoleteFields( RimWellPathCompletions, RimWellPathCompletions_obsolete, "2020.10" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellPathCompletions_obsolete::RimWellPathCompletions_obsolete( RimWellPathCompletions& owner )
    : caf::PdmObsoleteFields<RimWellPathCompletions>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_wellNameForExport, "WellNameForExport", QString() );
    CAF_PDM_InitObsoleteField( owner, &m_wellGroupName, "WellGroupNameForExport", QString() );
    CAF_PDM_InitObsoleteField( owner, &m_referenceDepth, "ReferenceDepthForExport", QString() );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_preferredFluidPhase, "WellTypeForExport" );
    CAF_PDM_InitObsoleteField( owner, &m_drainageRadiusForPI, "DrainageRadiusForPI", QString( "0.0" ) );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_gasInflowEquation, "GasInflowEq" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_automaticWellShutIn, "AutoWellShutIn" );
    CAF_PDM_InitObsoleteField( owner, &m_allowWellCrossFlow, "AllowWellCrossFlow", true );
    CAF_PDM_InitObsoleteField( owner, &m_wellBoreFluidPVTTable, "WellBoreFluidPVTTable", 0 );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_hydrostaticDensity, "HydrostaticDensity" );
    CAF_PDM_InitObsoleteField( owner, &m_fluidInPlaceRegion, "FluidInPlaceRegion", 0 );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellPathCompletions_obsolete::propagate( RimWellPathCompletions& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2020.10.1.2" ) ) return;

    std::vector<RimWellPath*> wellPathHierarchy = owner.allAncestorsOrThisOfType<RimWellPath>();
    if ( wellPathHierarchy.empty() ) return;

    RimWellPath* topLevelWellPath = wellPathHierarchy.back();
    auto         settings         = topLevelWellPath->completionSettings();

    settings->m_wellNameForExport     = m_wellNameForExport;
    settings->m_preferredFluidPhase   = m_preferredFluidPhase;
    settings->m_gasInflowEquation     = m_gasInflowEquation;
    settings->m_automaticWellShutIn   = m_automaticWellShutIn;
    settings->m_allowWellCrossFlow    = m_allowWellCrossFlow;
    settings->m_wellBoreFluidPVTTable = m_wellBoreFluidPVTTable;
    settings->m_hydrostaticDensity    = m_hydrostaticDensity;
    settings->m_fluidInPlaceRegion    = m_fluidInPlaceRegion;
}
