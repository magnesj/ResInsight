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

#include "RimCellFilterCollection_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimCellRangeFilter.h"

#include <vector>

RIA_PDM_RegisterObsoleteFields( RimCellFilterCollection, RimCellFilterCollection_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimCellFilterCollection_obsolete::RimCellFilterCollection_obsolete( RimCellFilterCollection& owner )
    : caf::PdmObsoleteFields<RimCellFilterCollection>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_rangeFilters, "RangeFilters" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimCellFilterCollection_obsolete::restructure( RimCellFilterCollection& owner )
{
    // The range filters are of a derived type, so they can not be moved with takeChild
    std::vector<RimCellRangeFilter*> filters = m_rangeFilters.childrenByType();
    m_rangeFilters.clearWithoutDelete();

    for ( auto* filter : filters )
    {
        owner.m_cellFilters.push_back( filter );
    }
}
