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

#include "RimWellPltPlot_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimWellLogPlot.h"

#include <utility>

RIA_PDM_RegisterObsoleteFields( RimWellPltPlot, RimWellPltPlot_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellPltPlot_obsolete::RimWellPltPlot_obsolete( RimWellPltPlot& owner )
    : caf::PdmObsoleteFields<RimWellPltPlot>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellLogPlot, "WellLog" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellPltPlot_obsolete::propagate( RimWellPltPlot& owner, const caf::PdmReadContext& context )
{
    if ( m_wellLogPlot )
    {
        RimWellLogPlot& wellLogPlot = owner;
        wellLogPlot                 = std::move( *m_wellLogPlot.value() );
        delete m_wellLogPlot;
        m_wellLogPlot = nullptr;
    }
}
