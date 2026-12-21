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

#include "RimPlotCurve_obsolete.h"

#include "RiaColorTools.h"
#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

RIA_PDM_RegisterObsoleteFields( RimPlotCurve, RimPlotCurve_obsolete, "2021.06" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimPlotCurve_obsolete::RimPlotCurve_obsolete( RimPlotCurve& owner )
    : caf::PdmObsoleteFields<RimPlotCurve>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_isUsingAutoName, "AutoName", false );

    CAF_PDM_InitObsoleteField( owner, &m_curveColor, "Color", RiaColorTools::textColor3f() );
    CAF_PDM_InitObsoleteField( owner, &m_fillColor, "FillColor", cvf::Color3f( -1.0, -1.0, -1.0 ) );
    CAF_PDM_InitObsoleteField( owner, &m_curveThickness, "Thickness", 1 );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_curveInterpolation, "CurveInterpolation" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_lineStyle, "LineStyle" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_fillStyle, "FillStyle" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_pointSymbol, "PointSymbol" );
    CAF_PDM_InitObsoleteField( owner, &m_symbolEdgeColor, "SymbolEdgeColor", RiaColorTools::textColor3f() );
    CAF_PDM_InitObsoleteField( owner, &m_symbolSkipPixelDistance, "SymbolSkipPxDist", 0.0f );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_symbolLabel, "SymbolLabel" );
    CAF_PDM_InitObsoleteField( owner, &m_symbolSize, "SymbolSize", 6 );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_symbolLabelPosition, "SymbolLabelPosition" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimPlotCurve_obsolete::propagate( RimPlotCurve& owner, const caf::PdmReadContext& context )
{
    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2021.06.0" ) )
    {
        moveAppearance( owner );
    }

    if ( RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2022.06.1" ) )
    {
        owner.m_namingMethod = m_isUsingAutoName() ? RiaDefines::ObjectNamingMethod::AUTO : RiaDefines::ObjectNamingMethod::CUSTOM;
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimPlotCurve_obsolete::moveAppearance( RimPlotCurve& owner )
{
    RimPlotCurveAppearance* appearance = owner.m_curveAppearance();

    appearance->setSymbolSize( m_symbolSize );
    appearance->setSymbolLabel( m_symbolLabel );
    appearance->setColor( m_curveColor );
    appearance->setLineThickness( m_curveThickness );
    appearance->setSymbolSkipDistance( m_symbolSkipPixelDistance );
    appearance->setSymbol( m_pointSymbol() );
    appearance->setLineStyle( m_lineStyle() );
    appearance->setFillStyle( m_fillStyle() );
    appearance->setFillColor( m_fillColor );
    appearance->setInterpolation( m_curveInterpolation() );
    appearance->setSymbolLabelPosition( m_symbolLabelPosition() );
    appearance->setSymbolEdgeColor( m_symbolEdgeColor );
}
