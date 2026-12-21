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

#include "RimEnsembleCurveSet_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"
#include "RimSummaryPlot.h"

#include "RiuPlotAxis.h"

RIA_PDM_RegisterObsoleteFields( RimEnsembleCurveSet, RimEnsembleCurveSet_obsolete, "2024.09" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEnsembleCurveSet_obsolete::RimEnsembleCurveSet_obsolete( RimEnsembleCurveSet& owner )
    : caf::PdmObsoleteFields<RimEnsembleCurveSet>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_colorForRealizations, "Color" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_plotAxis, "PlotAxis" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEnsembleCurveSet_obsolete::propagate( RimEnsembleCurveSet& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2024.09" ) )
    {
        if ( owner.m_colorMode == RimEnsembleCurveSet::ColorMode::SINGLE_COLOR )
        {
            owner.m_mainEnsembleColor = m_colorForRealizations;
        }
    }

    if ( owner.m_yPlotAxisProperties.value() == nullptr )
    {
        auto plot = owner.firstAncestorOrThisOfType<RimSummaryPlot>();
        if ( plot )
        {
            owner.m_yPlotAxisProperties = plot->axisPropertiesForPlotAxis( RiuPlotAxis( m_plotAxis() ) );
        }
    }
}
