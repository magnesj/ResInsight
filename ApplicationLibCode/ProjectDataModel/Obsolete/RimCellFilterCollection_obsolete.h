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

#include "RimCellFilterCollection.h"

#include "cafPdmChildArrayField.h"
#include "cafPdmObsoleteFields.h"

class RimCellRangeFilter;

//==================================================================================================
/// The old CellRangeFilterCollection had the range filters in a separate field. They are moved to the
/// cell filters.
//==================================================================================================
class RimCellFilterCollection_obsolete : public caf::PdmObsoleteFields<RimCellFilterCollection>
{
public:
    explicit RimCellFilterCollection_obsolete( RimCellFilterCollection& owner );

protected:
    void restructure( RimCellFilterCollection& owner ) override;

private:
    caf::PdmChildArrayField<RimCellRangeFilter*> m_rangeFilters;
};
