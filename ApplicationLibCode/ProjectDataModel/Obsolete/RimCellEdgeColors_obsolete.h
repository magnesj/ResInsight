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

#include "RimCellEdgeColors.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

class RimEclipseCellColors;

//==================================================================================================
/// The cell edge result used to be a single result variable. It is now one of the selected keywords.
//==================================================================================================
class RimCellEdgeColors_obsolete : public caf::PdmObsoleteFields<RimCellEdgeColors>
{
public:
    explicit RimCellEdgeColors_obsolete( RimCellEdgeColors& owner );

protected:
    void propagate( RimCellEdgeColors& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimEclipseCellColors*> m_singleVarEdgeResultColors;
};
