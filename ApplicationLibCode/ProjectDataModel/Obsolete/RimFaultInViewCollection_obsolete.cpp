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

#include "RimFaultInViewCollection_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimFaultInViewCollection, RimFaultInViewCollection_obsolete, "2023.03" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimFaultInViewCollection_obsolete::RimFaultInViewCollection_obsolete( RimFaultInViewCollection& owner )
    : caf::PdmObsoleteFields<RimFaultInViewCollection>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_showFaultsOutsideFilters, "ShowFaultsOutsideFilters", true );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimFaultInViewCollection_obsolete::propagate( RimFaultInViewCollection& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2023.03.0" ) )
    {
        owner.m_applyCellFilters = !m_showFaultsOutsideFilters();
    }
}