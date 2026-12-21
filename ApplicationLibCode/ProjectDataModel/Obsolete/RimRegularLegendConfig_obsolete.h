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

#include "RimRegularLegendConfig.h"

#include "cafAppEnum.h"
#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The color range mode has been replaced by a color legend object.
//==================================================================================================
class RimRegularLegendConfig_obsolete : public caf::PdmObsoleteFields<RimRegularLegendConfig>
{
public:
    explicit RimRegularLegendConfig_obsolete( RimRegularLegendConfig& owner );

protected:
    void propagate( RimRegularLegendConfig& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<caf::AppEnum<RimRegularLegendConfig::ColorRangesType>> m_colorRangeMode;
};
