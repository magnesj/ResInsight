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

#include "RimSummaryTable_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include <cmath>
#include <limits>

RIA_PDM_RegisterObsoleteFields( RimSummaryTable, RimSummaryTable_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimSummaryTable_obsolete::RimSummaryTable_obsolete( RimSummaryTable& owner )
    : caf::PdmObsoleteFields<RimSummaryTable>( owner )
{
    // The default is NaN to detect if the keyword was present in the project file
    CAF_PDM_InitObsoleteField( owner, &m_thresholdValue, "ThresholdValue", std::numeric_limits<double>::quiet_NaN() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSummaryTable_obsolete::propagate( RimSummaryTable& owner, const caf::PdmReadContext& context )
{
    // The threshold was always applied in older project files, and kept rows with at least one value equal to or above the
    // threshold. A threshold of 0.0 (the old default) only excluded rows where all values are negative. Such rows are rare for
    // rates, so a threshold of 0.0 is not migrated, and these rows are now kept.
    if ( !std::isnan( m_thresholdValue() ) && m_thresholdValue() != 0.0 )
    {
        const auto valueFilter  = RimSummaryTableTools::valueFilterFromLegacyThreshold( m_thresholdValue() );
        owner.m_valueFilterType = valueFilter.type;
        owner.m_lowerThreshold  = valueFilter.lowerThreshold;
    }
}
