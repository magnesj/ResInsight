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

#include "RimAsciiDataCurve_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimAsciiDataCurve, RimAsciiDataCurve_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimAsciiDataCurve_obsolete::RimAsciiDataCurve_obsolete( RimAsciiDataCurve& owner )
    : caf::PdmObsoleteFields<RimAsciiDataCurve>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_title, "Title" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimAsciiDataCurve_obsolete::propagate( RimAsciiDataCurve& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2024.09.2" ) ) return;

    if ( owner.m_namingMethod() == RiaDefines::ObjectNamingMethod::AUTO )
    {
        owner.setCustomName( m_title() );
        owner.m_isNameRestoredFromObsoleteTitle = true;
    }
}
