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

#pragma once

#include "RimFishbones.h"
#include "RimFishbonesDefines.h"

#include "cafAppEnum.h"
#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <vector>

//==================================================================================================
/// The location of the subs was moved to RimMultipleValveLocations.
//==================================================================================================
class RimFishbones_obsolete : public caf::PdmObsoleteFields<RimFishbones>
{
public:
    explicit RimFishbones_obsolete( RimFishbones& owner );

protected:
    void propagate( RimFishbones& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<caf::AppEnum<RimFishbonesDefines::LocationType_OBSOLETE>> m_subsLocationMode;
    caf::PdmField<double>                                                   m_rangeStart;
    caf::PdmField<double>                                                   m_rangeEnd;
    caf::PdmField<double>                                                   m_rangeSubSpacing;
    caf::PdmField<int>                                                      m_rangeSubCount;
    caf::PdmField<std::vector<double>>                                      m_locationOfSubs; // Given in measured depth
};
