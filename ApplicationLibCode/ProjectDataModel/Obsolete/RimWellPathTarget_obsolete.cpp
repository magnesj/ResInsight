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

#include "RimWellPathTarget_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimWellPathTarget, RimWellPathTarget_obsolete, "2021.10" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellPathTarget_obsolete::RimWellPathTarget_obsolete( RimWellPathTarget& owner )
    : caf::PdmObsoleteFields<RimWellPathTarget>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_targetType, "TargetType" );
    CAF_PDM_InitObsoleteField( owner, &m_hasTangentConstraint, "HasTangentConstraint", false );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellPathTarget_obsolete::propagate( RimWellPathTarget& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2021.10.2" ) ) return;

    if ( m_targetType() == RimWellPathTarget::TargetTypeEnum::POINT_AND_TANGENT )
    {
        owner.m_useFixedAzimuth     = true;
        owner.m_useFixedInclination = true;
    }
}
