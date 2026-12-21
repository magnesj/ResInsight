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

#include "RimPlotCurve.h"

#include "cafPdmField.h"
#include "cafPdmFieldCvfColor.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The appearance of the curve was moved to RimPlotCurveAppearance in 2021.06, and the automatic name
/// flag was replaced by a naming method in 2022.06.
//==================================================================================================
class RimPlotCurve_obsolete : public caf::PdmObsoleteFields<RimPlotCurve>
{
public:
    explicit RimPlotCurve_obsolete( RimPlotCurve& owner );

protected:
    void propagate( RimPlotCurve& owner, const caf::PdmReadContext& context ) override;

private:
    void moveAppearance( RimPlotCurve& owner );

private:
    caf::PdmField<bool>                                       m_isUsingAutoName;
    caf::PdmField<QString>                                    m_symbolLabel;
    caf::PdmField<int>                                        m_symbolSize;
    caf::PdmField<cvf::Color3f>                               m_curveColor;
    caf::PdmField<int>                                        m_curveThickness;
    caf::PdmField<float>                                      m_symbolSkipPixelDistance;
    caf::PdmField<RimPlotCurveAppearance::PointSymbol>        m_pointSymbol;
    caf::PdmField<RimPlotCurveAppearance::LineStyle>          m_lineStyle;
    caf::PdmField<RimPlotCurveAppearance::FillStyle>          m_fillStyle;
    caf::PdmField<cvf::Color3f>                               m_fillColor;
    caf::PdmField<RimPlotCurveAppearance::CurveInterpolation> m_curveInterpolation;
    caf::PdmField<RimPlotCurveAppearance::LabelPosition>      m_symbolLabelPosition;
    caf::PdmField<cvf::Color3f>                               m_symbolEdgeColor;
};
