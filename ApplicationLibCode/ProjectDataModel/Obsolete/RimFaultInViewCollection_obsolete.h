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

#include "RimFaultInViewCollection.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// Show Faults Outside Filters was replaced by Use Cell Filters for Faults, with inverted meaning.
//==================================================================================================
class RimFaultInViewCollection_obsolete : public caf::PdmObsoleteFields<RimFaultInViewCollection>
{
public:
    explicit RimFaultInViewCollection_obsolete( RimFaultInViewCollection& owner );

protected:
    void propagate( RimFaultInViewCollection& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<bool> m_showFaultsOutsideFilters;
};