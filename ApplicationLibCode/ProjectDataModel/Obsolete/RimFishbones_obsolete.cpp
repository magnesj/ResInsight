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

#include "RimFishbones_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimMultipleValveLocations.h"

#include <limits>

RIA_PDM_RegisterObsoleteFields( RimFishbones, RimFishbones_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimFishbones_obsolete::RimFishbones_obsolete( RimFishbones& owner )
    : caf::PdmObsoleteFields<RimFishbones>( owner )
{
    CAF_PDM_InitObsoleteField( owner,
                               &m_subsLocationMode,
                               "SubsLocationMode",
                               caf::AppEnum<RimFishbonesDefines::LocationType_OBSOLETE>(
                                   RimFishbonesDefines::LocationType_OBSOLETE::FB_SUB_UNDEFINED ) );
    CAF_PDM_InitObsoleteField( owner, &m_rangeStart, "RangeStart", std::numeric_limits<double>::infinity() );
    CAF_PDM_InitObsoleteField( owner, &m_rangeEnd, "RangeEnd", std::numeric_limits<double>::infinity() );
    CAF_PDM_InitObsoleteField( owner, &m_rangeSubSpacing, "RangeSubSpacing", std::numeric_limits<double>::infinity() );
    CAF_PDM_InitObsoleteField( owner, &m_rangeSubCount, "RangeSubCount", -1 );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_locationOfSubs, "LocationOfSubs" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimFishbones_obsolete::propagate( RimFishbones& owner, const caf::PdmReadContext& context )
{
    RimMultipleValveLocations::LocationType locationType = RimMultipleValveLocations::VALVE_UNDEFINED;
    if ( m_subsLocationMode() == RimFishbonesDefines::LocationType_OBSOLETE::FB_SUB_COUNT_END )
    {
        locationType = RimMultipleValveLocations::VALVE_COUNT;
    }
    else if ( m_subsLocationMode() == RimFishbonesDefines::LocationType_OBSOLETE::FB_SUB_SPACING_END )
    {
        locationType = RimMultipleValveLocations::VALVE_SPACING;
    }
    else if ( m_subsLocationMode() == RimFishbonesDefines::LocationType_OBSOLETE::FB_SUB_USER_DEFINED )
    {
        locationType = RimMultipleValveLocations::VALVE_CUSTOM;
    }

    owner.m_valveLocations->initFields( locationType, m_rangeStart(), m_rangeEnd(), m_rangeSubSpacing(), m_rangeSubCount(), m_locationOfSubs() );
}
