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

#include "RimSummaryPlot.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

class RimPlotAxisProperties;
class RimSummaryTimeAxisProperties;

//==================================================================================================
/// The axis properties were moved to a list of axis properties in 2021.10.
//==================================================================================================
class RimSummaryPlot_obsolete : public caf::PdmObsoleteFields<RimSummaryPlot>
{
public:
    explicit RimSummaryPlot_obsolete( RimSummaryPlot& owner );

protected:
    void propagate( RimSummaryPlot& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimPlotAxisProperties*>        m_leftYAxisProperties;
    caf::PdmChildField<RimPlotAxisProperties*>        m_rightYAxisProperties;
    caf::PdmChildField<RimPlotAxisProperties*>        m_bottomAxisProperties;
    caf::PdmChildField<RimSummaryTimeAxisProperties*> m_timeAxisProperties;
};
