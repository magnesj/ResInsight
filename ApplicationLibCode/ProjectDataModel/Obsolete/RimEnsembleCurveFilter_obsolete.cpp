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

#include "RimEnsembleCurveFilter_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

#include <limits>

RIA_PDM_RegisterObsoleteFields( RimEnsembleCurveFilter, RimEnsembleCurveFilter_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEnsembleCurveFilter_obsolete::RimEnsembleCurveFilter_obsolete( RimEnsembleCurveFilter& owner )
    : caf::PdmObsoleteFields<RimEnsembleCurveFilter>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_minValue, "MinValue", -std::numeric_limits<double>::infinity() );
    CAF_PDM_InitObsoleteField( owner, &m_maxValue, "MaxValue", std::numeric_limits<double>::infinity() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEnsembleCurveFilter_obsolete::propagate( RimEnsembleCurveFilter& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2025.04.0" ) )
    {
        owner.m_valueRange = std::pair<double, double>( m_minValue, m_maxValue );
    }
}
