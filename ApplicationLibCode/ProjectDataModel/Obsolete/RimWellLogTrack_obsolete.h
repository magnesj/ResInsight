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

#include "RimWellLogTrack.h"

#include "RiaPlotDefines.h"
#include "RiaWellLogTrackDefines.h"

#include "RimWellLogPlot.h"

#include "cafAppEnum.h"
#include "cafFontTools.h"
#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"
#include "cafPdmPtrField.h"

//==================================================================================================
/// The property axis, formation, region annotation and well path attribute settings were moved to
/// separate settings objects in 2025.12.
//==================================================================================================
class RimWellLogTrack_obsolete : public caf::PdmObsoleteFields<RimWellLogTrack>
{
public:
    explicit RimWellLogTrack_obsolete( RimWellLogTrack& owner );

protected:
    void propagate( RimWellLogTrack& owner, const caf::PdmReadContext& context ) override;

private:
    void movePropertyAxisSettings( RimWellLogTrack& owner );
    void moveFormationSettings( RimWellLogTrack& owner );
    void moveRegionAnnotationSettings( RimWellLogTrack& owner );
    void moveWellPathAttributeSettings( RimWellLogTrack& owner );

private:
    // Property value axis
    caf::PdmField<bool>                         m_isPropertyAxisEnabled;
    caf::PdmField<double>                       m_visiblePropertyValueRangeMin;
    caf::PdmField<double>                       m_visiblePropertyValueRangeMax;
    caf::PdmField<bool>                         m_isAutoScalePropertyValuesEnabled;
    caf::PdmField<bool>                         m_isPropertyLogarithmicScaleEnabled;
    caf::PdmField<bool>                         m_invertPropertyValueAxis;
    caf::PdmField<RimWellLogPlot::AxisGridEnum> m_propertyValueAxisGridVisibility;
    caf::PdmField<bool>                         m_propertyAxisMinAndMaxTicksOnly;
    caf::PdmField<bool>                         m_explicitTickIntervalsPropertyValueAxis;
    caf::PdmField<double>                       m_majorTickIntervalPropertyAxis;
    caf::PdmField<double>                       m_minorTickIntervalPropertyAxis;

    // Region annotation
    caf::PdmField<RimWellLogTrack::RegionAnnotationTypeEnum>    m_regionAnnotationType;
    caf::PdmField<RimWellLogTrack::RegionAnnotationDisplayEnum> m_regionAnnotationDisplay;
    caf::PdmPtrField<RimColorLegend*>                           m_colorShadingLegend;
    caf::PdmField<int>                                          m_colorShadingTransparency;
    caf::PdmField<bool>                                         m_showRegionLabels;
    caf::PdmField<caf::FontTools::RelativeSizeEnum>             m_regionLabelFontSize;

    // Formation
    caf::PdmField<caf::AppEnum<RiaDefines::WellLogTrackFormationSource>> m_formationSource;
    caf::PdmPtrField<RimCase*>                                           m_formationCase;
    caf::PdmField<caf::AppEnum<RiaDefines::WellLogTrackTrajectoryType>>  m_formationTrajectoryType;
    caf::PdmPtrField<RimWellPath*>                                       m_formationWellPathForSourceCase;
    caf::PdmPtrField<RimWellPath*>                                       m_formationWellPathForSourceWellPath;
    caf::PdmField<QString>                                               m_formationSimWellName;
    caf::PdmField<int>                                                   m_formationBranchIndex;
    caf::PdmField<caf::AppEnum<RiaDefines::WellLogTrackFormationLevel>>  m_formationLevel;
    caf::PdmField<bool>                                                  m_showFormationFluids;
    caf::PdmField<bool>                                                  m_formationBranchDetection;

    // Well path attributes
    caf::PdmField<bool>                               m_showWellPathAttributes;
    caf::PdmField<bool>                               m_showWellPathCompletions;
    caf::PdmField<bool>                               m_showWellPathComponentsBothSides;
    caf::PdmField<bool>                               m_showWellPathComponentLabels;
    caf::PdmField<bool>                               m_wellPathAttributesInLegend;
    caf::PdmField<bool>                               m_wellPathCompletionsInLegend;
    caf::PdmPtrField<RimWellPath*>                    m_wellPathComponentSource;
    caf::PdmPtrField<RimWellPathAttributeCollection*> m_wellPathAttributeCollection;
    caf::PdmField<double>                             m_overburdenHeight;
    caf::PdmField<double>                             m_underburdenHeight;
};
