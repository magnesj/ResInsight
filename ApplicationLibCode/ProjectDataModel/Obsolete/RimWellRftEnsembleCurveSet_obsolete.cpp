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

#include "RimWellRftEnsembleCurveSet_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "Appearance/RimCurveSetAppearance.h"
#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimWellRftEnsembleCurveSet, RimWellRftEnsembleCurveSet_obsolete, "2025.04" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellRftEnsembleCurveSet_obsolete::RimWellRftEnsembleCurveSet_obsolete( RimWellRftEnsembleCurveSet& owner )
    : caf::PdmObsoleteFields<RimWellRftEnsembleCurveSet>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_ensembleColorMode, "ColorMode", RimEnsembleCurveSetColorManager::ColorMode::SINGLE_COLOR );
    CAF_PDM_InitObsoleteField( owner, &m_ensembleParameter, "EnsembleParameter", QString( "" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellRftEnsembleCurveSet_obsolete::propagate( RimWellRftEnsembleCurveSet& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2025.04.3" ) )
    {
        owner.m_appearance->setColorMode( m_ensembleColorMode() );
        owner.m_appearance->setEnsembleParameter( m_ensembleParameter() );
    }
}
