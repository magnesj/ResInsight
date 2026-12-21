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

#include "RimWellEventWellSpec.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <QString>

//==================================================================================================
/// Project files written between #14958 and #15108 store the pressure drop on WELLSPEC events. It is now
/// set by SEGMENTSPEC events. Stored as text to detect project files without a pressure drop.
//==================================================================================================
class RimWellEventWellSpec_obsolete : public caf::PdmObsoleteFields<RimWellEventWellSpec>
{
public:
    explicit RimWellEventWellSpec_obsolete( RimWellEventWellSpec& owner );

protected:
    void propagate( RimWellEventWellSpec& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<QString> m_pressureDrop;
    caf::PdmField<QString> m_baselinePressureDrop;
};
