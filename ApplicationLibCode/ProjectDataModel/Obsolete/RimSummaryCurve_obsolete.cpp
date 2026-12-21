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

#include "RimSummaryCurve_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"
#include "RimSummaryPlot.h"

#include "RiuPlotAxis.h"

RIA_PDM_RegisterObsoleteFields( RimSummaryCurve, RimSummaryCurve_obsolete, "2021.01" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimSummaryCurve_obsolete::RimSummaryCurve_obsolete( RimSummaryCurve& owner )
    : caf::PdmObsoleteFields<RimSummaryCurve>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_plotAxis, "PlotAxis" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSummaryCurve_obsolete::propagate( RimSummaryCurve& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2021" ) ) return;
    if ( owner.m_yPlotAxisProperties.value() != nullptr ) return;

    if ( auto plot = owner.firstAncestorOrThisOfType<RimSummaryPlot>() )
    {
        owner.m_yPlotAxisProperties = plot->axisPropertiesForPlotAxis( RiuPlotAxis( m_plotAxis() ) );
    }
}
