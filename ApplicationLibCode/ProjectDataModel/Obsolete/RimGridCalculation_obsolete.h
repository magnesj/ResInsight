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

#include "RimGridCalculation.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The boolean "apply to all cases" was replaced by the additional cases type.
//==================================================================================================
class RimGridCalculation_obsolete : public caf::PdmObsoleteFields<RimGridCalculation>
{
public:
    explicit RimGridCalculation_obsolete( RimGridCalculation& owner );

protected:
    void propagate( RimGridCalculation& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<bool> m_applyToAllCases;
};
