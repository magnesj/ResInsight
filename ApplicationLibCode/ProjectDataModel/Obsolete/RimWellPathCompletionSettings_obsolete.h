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

#include "RimWellPathCompletionSettings.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <QString>

//==================================================================================================
/// The reference depth and the drainage radius were stored as text until 2025.09. The WELSEGS header
/// settings were stored here by some project file versions, and are now owned by the segment collection.
//==================================================================================================
class RimWellPathCompletionSettings_obsolete : public caf::PdmObsoleteFields<RimWellPathCompletionSettings>
{
public:
    explicit RimWellPathCompletionSettings_obsolete( RimWellPathCompletionSettings& owner );

protected:
    void propagate( RimWellPathCompletionSettings& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<RimWellPathCompletionSettings::PressureDropEnum>   m_pressureDrop;
    caf::PdmField<RimWellPathCompletionSettings::LengthAndDepthEnum> m_lengthAndDepth;
    caf::PdmField<QString>                                           m_referenceDepth;
    caf::PdmField<QString>                                           m_drainageRadiusForPI;
};
