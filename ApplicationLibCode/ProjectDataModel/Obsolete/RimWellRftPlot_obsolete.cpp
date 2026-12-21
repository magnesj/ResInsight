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

#include "RimWellRftPlot_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimWellLogPlot.h"

#include <utility>

RIA_PDM_RegisterObsoleteFields( RimWellRftPlot, RimWellRftPlot_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellRftPlot_obsolete::RimWellRftPlot_obsolete( RimWellRftPlot& owner )
    : caf::PdmObsoleteFields<RimWellRftPlot>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellLogPlot, "WellLog" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellRftPlot_obsolete::propagate( RimWellRftPlot& owner, const caf::PdmReadContext& context )
{
    if ( m_wellLogPlot )
    {
        RimWellLogPlot& wellLogPlot = owner;
        wellLogPlot                 = std::move( *m_wellLogPlot.value() );
        delete m_wellLogPlot;
        m_wellLogPlot = nullptr;
    }
}
