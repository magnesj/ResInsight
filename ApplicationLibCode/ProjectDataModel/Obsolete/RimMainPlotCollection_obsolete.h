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

#include "RimMainPlotCollection.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"
#include "cafPdmPointer.h"

#include <vector>

class RimSummaryCrossPlotCollection;
class RimSummaryPlot;
class RimSummaryPlotCollection;

//==================================================================================================
/// Summary plots and cross plots stored in old plot collections are moved into summary multi plots.
//==================================================================================================
class RimMainPlotCollection_obsolete : public caf::PdmObsoleteFields<RimMainPlotCollection>
{
public:
    explicit RimMainPlotCollection_obsolete( RimMainPlotCollection& owner );

protected:
    void restructure( RimMainPlotCollection& owner ) override;
    void propagate( RimMainPlotCollection& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimSummaryCrossPlotCollection*> m_summaryCrossPlotCollection;
    caf::PdmChildField<RimSummaryPlotCollection*>      m_summaryPlotCollection;

    // Plots created from cross plots. The curves are assigned to axes when references are resolved.
    std::vector<caf::PdmPointer<RimSummaryPlot>> m_plotsFromCrossPlots;
};
