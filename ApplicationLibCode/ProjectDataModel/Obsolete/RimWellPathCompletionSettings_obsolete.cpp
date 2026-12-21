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

#include "RimWellPathCompletionSettings_obsolete.h"

#include "RiaObsoleteFieldMacros.h"
#include "RiaStdStringTools.h"

#include "RimObsoleteTools.h"
#include "RimWellPath.h"

RIA_PDM_RegisterObsoleteFields( RimWellPathCompletionSettings, RimWellPathCompletionSettings_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellPathCompletionSettings_obsolete::RimWellPathCompletionSettings_obsolete( RimWellPathCompletionSettings& owner )
    : caf::PdmObsoleteFields<RimWellPathCompletionSettings>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_referenceDepth, "ReferenceDepthForExport", QString() );
    CAF_PDM_InitObsoleteField( owner, &m_drainageRadiusForPI, "DrainageRadiusForPI", QString( "0.0" ) );

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_pressureDrop, "PressureDrop" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_lengthAndDepth, "LengthAndDepth" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellPathCompletionSettings_obsolete::propagate( RimWellPathCompletionSettings& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2025.09" ) )
    {
        double      tmpValue = 0.0;
        std::string refDepth = m_referenceDepth.v().toStdString();
        if ( RiaStdStringTools::isNumber( refDepth, '.' ) )
        {
            if ( RiaStdStringTools::toDouble( refDepth, tmpValue ) )
            {
                if ( tmpValue != 0.0 )
                {
                    owner.m_referenceDepth = std::optional<double>( tmpValue );
                }
            }
        }

        std::string radius = m_drainageRadiusForPI.v().toStdString();
        if ( RiaStdStringTools::isNumber( radius, '.' ) )
        {
            if ( RiaStdStringTools::toDouble( radius, tmpValue ) )
            {
                if ( tmpValue != 0.0 )
                {
                    owner.m_drainageRadius = std::optional<double>( tmpValue );
                }
            }
        }
    }

    // The well path applies the WELSEGS header settings in initAfterRead, after it has imported the legacy MSW parameters
    if ( auto* wellPath = owner.firstAncestorOfType<RimWellPath>() )
    {
        wellPath->setLegacyWelsegsSettings( m_pressureDrop().value(), m_lengthAndDepth().value() );
    }
}
