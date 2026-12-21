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

#include "RimEnsembleCurveSet.h"

#include "cafAppEnum.h"
#include "cafPdmField.h"
#include "cafPdmFieldCvfColor.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The color of the realizations was replaced by the main ensemble color, and the plot axis by plot axis
/// properties, in 2024.09.
//==================================================================================================
class RimEnsembleCurveSet_obsolete : public caf::PdmObsoleteFields<RimEnsembleCurveSet>
{
public:
    explicit RimEnsembleCurveSet_obsolete( RimEnsembleCurveSet& owner );

protected:
    void propagate( RimEnsembleCurveSet& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<cvf::Color3f>                       m_colorForRealizations;
    caf::PdmField<caf::AppEnum<RiaDefines::PlotAxis>> m_plotAxis;
};
