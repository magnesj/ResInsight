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

#include "RimRegularLegendConfig_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimColorLegend.h"

RIA_PDM_RegisterObsoleteFields( RimRegularLegendConfig, RimRegularLegendConfig_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimRegularLegendConfig_obsolete::RimRegularLegendConfig_obsolete( RimRegularLegendConfig& owner )
    : caf::PdmObsoleteFields<RimRegularLegendConfig>( owner )
{
    CAF_PDM_InitObsoleteField( owner,
                               &m_colorRangeMode,
                               "ColorRangeMode",
                               caf::AppEnum<RimRegularLegendConfig::ColorRangesType>( RimRegularLegendConfig::ColorRangesType::UNDEFINED ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimRegularLegendConfig_obsolete::propagate( RimRegularLegendConfig& owner, const caf::PdmReadContext& context )
{
    if ( m_colorRangeMode() != RimRegularLegendConfig::ColorRangesType::UNDEFINED )
    {
        owner.m_colorLegend = RimRegularLegendConfig::mapToColorLegend( m_colorRangeMode() );
    }
}
