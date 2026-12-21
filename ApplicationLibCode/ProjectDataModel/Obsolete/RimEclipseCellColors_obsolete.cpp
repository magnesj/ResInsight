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

#include "RimEclipseCellColors_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimRegularLegendConfig.h"

RIA_PDM_RegisterObsoleteFields( RimEclipseCellColors, RimEclipseCellColors_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEclipseCellColors_obsolete::RimEclipseCellColors_obsolete( RimEclipseCellColors& owner )
    : caf::PdmObsoleteFields<RimEclipseCellColors>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_legendConfig, "LegendDefinition" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEclipseCellColors_obsolete::restructure( RimEclipseCellColors& owner )
{
    m_movedLegendConfig = m_legendConfig();

    takeChild( m_legendConfig, owner.m_legendConfigData );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEclipseCellColors_obsolete::propagate( RimEclipseCellColors& owner, const caf::PdmReadContext& context )
{
    if ( m_movedLegendConfig.isNull() ) return;

    RimRegularLegendConfig* legendConfig = m_movedLegendConfig;
    legendConfig->changed.connect( &owner, &RimEclipseCellColors::onLegendConfigChanged );

    owner.m_legendConfigPtrField = legendConfig;
}
