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

#include "RimObservedFmuRftData_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

RIA_PDM_RegisterObsoleteFields( RimObservedFmuRftData, RimObservedFmuRftData_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimObservedFmuRftData_obsolete::RimObservedFmuRftData_obsolete( RimObservedFmuRftData& owner )
    : caf::PdmObsoleteFields<RimObservedFmuRftData>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_directoryPath, "Directory" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimObservedFmuRftData_obsolete::propagate( RimObservedFmuRftData& owner, const caf::PdmReadContext& context )
{
    if ( owner.m_directoryPath().path().isEmpty() )
    {
        owner.m_directoryPath = caf::FilePath( m_directoryPath() );
    }
}
