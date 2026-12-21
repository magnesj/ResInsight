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

#include "RimWellLogTrack_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimCase.h"
#include "RimColorLegend.h"
#include "RimObsoleteTools.h"
#include "RimWellLogFormationSettings.h"
#include "RimWellLogPropertyAxisSettings.h"
#include "RimWellLogRegionAnnotationSettings.h"
#include "RimWellLogWellPathAttributeSettings.h"
#include "RimWellPath.h"
#include "RimWellPathAttributeCollection.h"

RIA_PDM_RegisterObsoleteFields( RimWellLogTrack, RimWellLogTrack_obsolete, "2025.12" );

namespace
{
constexpr double visibleRangeMinDefault = -10.0;
constexpr double visibleRangeMaxDefault = 100.0;
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellLogTrack_obsolete::RimWellLogTrack_obsolete( RimWellLogTrack& owner )
    : caf::PdmObsoleteFields<RimWellLogTrack>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_visiblePropertyValueRangeMin, "VisibleXRangeMin", visibleRangeMinDefault );
    CAF_PDM_InitObsoleteField( owner, &m_visiblePropertyValueRangeMax, "VisibleXRangeMax", visibleRangeMaxDefault );
    CAF_PDM_InitObsoleteField( owner, &m_isAutoScalePropertyValuesEnabled, "AutoScaleX", true );
    CAF_PDM_InitObsoleteField( owner, &m_isPropertyLogarithmicScaleEnabled, "LogarithmicScaleX", false );
    CAF_PDM_InitObsoleteField( owner, &m_invertPropertyValueAxis, "InvertPropertyValueAxis", false );
    CAF_PDM_InitObsoleteField( owner, &m_isPropertyAxisEnabled, "IsPropertyAxisEnabled", true );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_propertyValueAxisGridVisibility, "ShowXGridLines" );
    CAF_PDM_InitObsoleteField( owner, &m_explicitTickIntervalsPropertyValueAxis, "ExplicitTickIntervals", false );
    CAF_PDM_InitObsoleteField( owner, &m_propertyAxisMinAndMaxTicksOnly, "MinAndMaxTicksOnly", false );
    CAF_PDM_InitObsoleteField( owner, &m_majorTickIntervalPropertyAxis, "MajorTickIntervals", 0.0 );
    CAF_PDM_InitObsoleteField( owner, &m_minorTickIntervalPropertyAxis, "MinorTickIntervals", 0.0 );

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_regionAnnotationType, "AnnotationType" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_regionAnnotationDisplay, "RegionDisplay" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_colorShadingLegend, "ColorShadingLegend" );
    CAF_PDM_InitObsoleteField( owner, &m_colorShadingTransparency, "ColorShadingTransparency", 50 );
    CAF_PDM_InitObsoleteField( owner, &m_showRegionLabels, "ShowFormationLabels", true );
    CAF_PDM_InitObsoleteField( owner, &m_regionLabelFontSize, "RegionLabelFontSize", caf::FontTools::RelativeSize::Small );

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationSource, "FormationSource" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationTrajectoryType, "FormationTrajectoryType" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationWellPathForSourceCase, "FormationWellPath" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationWellPathForSourceWellPath, "FormationWellPathForSourceWellPath" );
    CAF_PDM_InitObsoleteField( owner, &m_formationSimWellName, "FormationSimulationWellName", QString( "None" ) );
    CAF_PDM_InitObsoleteField( owner, &m_formationBranchIndex, "FormationBranchIndex", 0 );
    CAF_PDM_InitObsoleteField( owner, &m_formationBranchDetection, "FormationBranchDetection", true );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationCase, "FormationCase" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_formationLevel, "FormationLevel" );
    CAF_PDM_InitObsoleteField( owner, &m_showFormationFluids, "ShowFormationFluids", false );

    CAF_PDM_InitObsoleteField( owner, &m_showWellPathAttributes, "ShowWellPathAttributes", false );
    CAF_PDM_InitObsoleteField( owner, &m_wellPathAttributesInLegend, "WellPathAttributesInLegend", true );
    CAF_PDM_InitObsoleteField( owner, &m_showWellPathCompletions, "ShowWellPathCompletions", true );
    CAF_PDM_InitObsoleteField( owner, &m_wellPathCompletionsInLegend, "WellPathCompletionsInLegend", true );
    CAF_PDM_InitObsoleteField( owner, &m_showWellPathComponentsBothSides, "ShowWellPathAttrBothSides", true );
    CAF_PDM_InitObsoleteField( owner, &m_showWellPathComponentLabels, "ShowWellPathAttrLabels", false );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellPathComponentSource, "AttributesWellPathSource" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellPathAttributeCollection, "AttributesCollection" );
    CAF_PDM_InitObsoleteField( owner, &m_overburdenHeight, "OverburdenHeight", 0.0 );
    CAF_PDM_InitObsoleteField( owner, &m_underburdenHeight, "UnderburdenHeight", 0.0 );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellLogTrack_obsolete::propagate( RimWellLogTrack& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2025.12.0" ) ) return;

    movePropertyAxisSettings( owner );
    moveFormationSettings( owner );
    moveRegionAnnotationSettings( owner );
    moveWellPathAttributeSettings( owner );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellLogTrack_obsolete::movePropertyAxisSettings( RimWellLogTrack& owner )
{
    auto* settings = owner.m_propertyAxisSettings.value();

    settings->setEnabled( m_isPropertyAxisEnabled() );
    settings->setVisibleRange( m_visiblePropertyValueRangeMin(), m_visiblePropertyValueRangeMax() );
    settings->setAutoScaleEnabled( m_isAutoScalePropertyValuesEnabled() );
    settings->setLogarithmicScaleEnabled( m_isPropertyLogarithmicScaleEnabled() );
    settings->setAxisInverted( m_invertPropertyValueAxis() );

    auto gridVisibility = m_propertyValueAxisGridVisibility();
    if ( gridVisibility == RimWellLogPlot::AXIS_GRID_MINOR )
    {
        gridVisibility = RimWellLogPlot::AXIS_GRID_MAJOR_AND_MINOR;
    }
    settings->setGridVisibility( gridVisibility );

    settings->setMinAndMaxTicksOnly( m_propertyAxisMinAndMaxTicksOnly() );
    settings->setExplicitTickIntervals( m_explicitTickIntervalsPropertyValueAxis() );
    if ( m_explicitTickIntervalsPropertyValueAxis() )
    {
        settings->setTickIntervals( m_majorTickIntervalPropertyAxis(), m_minorTickIntervalPropertyAxis() );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellLogTrack_obsolete::moveFormationSettings( RimWellLogTrack& owner )
{
    auto* settings = owner.m_formationSettings.value();

    settings->setFormationSource( m_formationSource() );
    settings->setFormationCase( m_formationCase() );
    settings->setTrajectoryType( m_formationTrajectoryType() );
    settings->setWellPathForSourceCase( m_formationWellPathForSourceCase() );
    settings->setWellPathForSourceWellPath( m_formationWellPathForSourceWellPath() );
    settings->setSimWellName( m_formationSimWellName() );
    settings->setBranchIndex( m_formationBranchIndex() );
    settings->setBranchDetection( m_formationBranchDetection() );
    settings->setFormationLevel( m_formationLevel() );
    settings->setShowFormationFluids( m_showFormationFluids() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellLogTrack_obsolete::moveRegionAnnotationSettings( RimWellLogTrack& owner )
{
    auto* settings = owner.m_regionAnnotationSettings.value();

    settings->setAnnotationType( m_regionAnnotationType() );
    settings->setAnnotationDisplay( m_regionAnnotationDisplay() );
    settings->setColorShadingLegend( m_colorShadingLegend() );
    settings->setColorShadingTransparency( m_colorShadingTransparency() );
    settings->setShowRegionLabels( m_showRegionLabels() );
    settings->setRegionLabelFontSize( m_regionLabelFontSize() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellLogTrack_obsolete::moveWellPathAttributeSettings( RimWellLogTrack& owner )
{
    auto* settings = owner.m_wellPathAttributeSettings.value();

    settings->setShowWellPathAttributes( m_showWellPathAttributes() );
    settings->setShowWellPathCompletions( m_showWellPathCompletions() );
    settings->setShowBothSides( m_showWellPathComponentsBothSides() );
    settings->setShowComponentLabels( m_showWellPathComponentLabels() );
    settings->setShowAttributesInLegend( m_wellPathAttributesInLegend() );
    settings->setShowCompletionsInLegend( m_wellPathCompletionsInLegend() );
    settings->setWellPathComponentSource( m_wellPathComponentSource() );
    settings->setWellPathAttributeCollection( m_wellPathAttributeCollection() );
    settings->setOverburdenHeight( m_overburdenHeight() );
    settings->setUnderburdenHeight( m_underburdenHeight() );
}
