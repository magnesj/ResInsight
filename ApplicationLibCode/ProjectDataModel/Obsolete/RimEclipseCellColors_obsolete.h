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

#include "RimEclipseCellColors.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"
#include "cafPdmPointer.h"

class RimRegularLegendConfig;

//==================================================================================================
/// The current legend config was NOT stored in <ResultVarLegendDefinitionList> in ResInsight up to v 1.3.7-dev.
/// The legend is moved to the list of legends, and is made the current legend.
//==================================================================================================
class RimEclipseCellColors_obsolete : public caf::PdmObsoleteFields<RimEclipseCellColors>
{
public:
    explicit RimEclipseCellColors_obsolete( RimEclipseCellColors& owner );

protected:
    void restructure( RimEclipseCellColors& owner ) override;
    void propagate( RimEclipseCellColors& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimRegularLegendConfig*> m_legendConfig;

    caf::PdmPointer<RimRegularLegendConfig> m_movedLegendConfig;
};
