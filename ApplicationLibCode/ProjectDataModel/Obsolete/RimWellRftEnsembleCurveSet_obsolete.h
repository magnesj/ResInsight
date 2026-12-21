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

#include "RimWellRftEnsembleCurveSet.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The color mode and the ensemble parameter were moved to the curve set appearance in 2025.04.
//==================================================================================================
class RimWellRftEnsembleCurveSet_obsolete : public caf::PdmObsoleteFields<RimWellRftEnsembleCurveSet>
{
public:
    explicit RimWellRftEnsembleCurveSet_obsolete( RimWellRftEnsembleCurveSet& owner );

protected:
    void propagate( RimWellRftEnsembleCurveSet& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<RimEnsembleCurveSetColorManager::ColorModeEnum> m_ensembleColorMode;
    caf::PdmField<QString>                                        m_ensembleParameter;
};
