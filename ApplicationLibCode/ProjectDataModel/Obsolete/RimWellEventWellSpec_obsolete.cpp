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

#include "RimWellEventWellSpec_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimCompletionEnums.h"
#include "RimWellEventTimeline.h"

#include <optional>

RIA_PDM_RegisterObsoleteFields( RimWellEventWellSpec, RimWellEventWellSpec_obsolete, "unknown" );

namespace
{
std::optional<RimCompletionEnums::PressureDropType> pressureDropFromText( const QString& text )
{
    using PressureDropEnum = caf::AppEnum<RimCompletionEnums::PressureDropType>;
    if ( text.isEmpty() || !PressureDropEnum::isValid( text ) ) return std::nullopt;
    return PressureDropEnum::fromText( text );
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellEventWellSpec_obsolete::RimWellEventWellSpec_obsolete( RimWellEventWellSpec& owner )
    : caf::PdmObsoleteFields<RimWellEventWellSpec>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_pressureDrop, "PressureDrop", QString() );
    CAF_PDM_InitObsoleteField( owner, &m_baselinePressureDrop, "BaselinePressureDrop", QString() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellEventWellSpec_obsolete::propagate( RimWellEventWellSpec& owner, const caf::PdmReadContext& context )
{
    const auto pressureDrop         = pressureDropFromText( m_pressureDrop() );
    const auto baselinePressureDrop = pressureDropFromText( m_baselinePressureDrop() );
    if ( !pressureDrop && !baselinePressureDrop ) return;

    // The timeline converts the pressure drop to SEGMENTSPEC events when the well paths have been initialized
    if ( auto* timeline = owner.firstAncestorOfType<RimWellEventTimeline>() )
    {
        timeline->setLegacyWellSpecPressureDrop( &owner, pressureDrop, baselinePressureDrop );
    }
}
