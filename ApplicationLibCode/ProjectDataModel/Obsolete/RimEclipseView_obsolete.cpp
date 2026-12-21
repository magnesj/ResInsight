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

#include "RimEclipseView_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimEclipseCase.h"

RIA_PDM_RegisterObsoleteFields( RimEclipseView, RimEclipseView_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEclipseView_obsolete::RimEclipseView_obsolete( RimEclipseView& owner )
    : caf::PdmObsoleteFields<RimEclipseView>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_customEclipseCase, "CustomEclipseCase" );
}
