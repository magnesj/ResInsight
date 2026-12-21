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
#include "RimWellPathCompletions.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <QString>

//==================================================================================================
/// The export settings were moved from the completions to the completion settings of the well path in 2020.10.
//==================================================================================================
class RimWellPathCompletions_obsolete : public caf::PdmObsoleteFields<RimWellPathCompletions>
{
public:
    explicit RimWellPathCompletions_obsolete( RimWellPathCompletions& owner );

protected:
    void propagate( RimWellPathCompletions& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<QString> m_wellNameForExport;
    caf::PdmField<QString> m_wellGroupName;

    caf::PdmField<QString>                                                m_referenceDepth;
    caf::PdmField<RimWellPathCompletionSettings::WellTypeEnum>            m_preferredFluidPhase;
    caf::PdmField<QString>                                                m_drainageRadiusForPI;
    caf::PdmField<RimWellPathCompletionSettings::GasInflowEnum>           m_gasInflowEquation;
    caf::PdmField<RimWellPathCompletionSettings::AutomaticWellShutInEnum> m_automaticWellShutIn;
    caf::PdmField<bool>                                                   m_allowWellCrossFlow;
    caf::PdmField<int>                                                    m_wellBoreFluidPVTTable;
    caf::PdmField<RimWellPathCompletionSettings::HydrostaticDensityEnum>  m_hydrostaticDensity;
    caf::PdmField<int>                                                    m_fluidInPlaceRegion;
};
