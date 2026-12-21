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

#include "RimEnsembleCurveFilter.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The min and max values were replaced by a value range in 2025.04.
//==================================================================================================
class RimEnsembleCurveFilter_obsolete : public caf::PdmObsoleteFields<RimEnsembleCurveFilter>
{
public:
    explicit RimEnsembleCurveFilter_obsolete( RimEnsembleCurveFilter& owner );

protected:
    void propagate( RimEnsembleCurveFilter& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<double> m_minValue;
    caf::PdmField<double> m_maxValue;
};
