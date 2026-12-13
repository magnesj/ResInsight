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

#include "cafAppEnum.h"
#include "cafPdmField.h"
#include "cafPdmFieldCvfColor.h"
#include "cafPdmObject.h"

//==================================================================================================
///
/// How a regular surface is displayed in a 3d view: the colored surface, contour lines, and whether
/// either is draped on the top of the visible geometry.
///
/// Owned by both RimSurfaceInView and RimSurfaceInViewCollection. A surface uses the settings of
/// the nearest collection above it unless it is set to use its own.
///
//==================================================================================================
class RimSurfaceDisplaySettings : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    enum class LineColorMode
    {
        CONTRAST_TO_SURFACE,
        SINGLE_COLOR
    };

public:
    RimSurfaceDisplaySettings();

    bool          showSurface() const;
    bool          projectSurfaceOnGeometry() const;
    bool          showContourLines() const;
    bool          projectLinesOnGeometry() const;
    LineColorMode lineColorMode() const;
    cvf::Color3f  lineColor() const;
    int           lineThickness() const;

    void setShowSurface( bool show );
    void setShowContourLines( bool show );
    void setProjectSurfaceOnGeometry( bool project );
    void setProjectLinesOnGeometry( bool project );

protected:
    void defineUiOrdering( QString uiConfigName, caf::PdmUiOrdering& uiOrdering ) override;
    void fieldChangedByUi( const caf::PdmFieldHandle* changedField, const QVariant& oldValue, const QVariant& newValue ) override;

private:
    // Draping needs the grid of an Eclipse view to cast rays against
    bool isDrapingAvailable() const;
    bool isReadOnlyBecauseOfCollection() const;

private:
    caf::PdmField<bool> m_showSurface;
    caf::PdmField<bool> m_projectSurfaceOnGeometry;
    caf::PdmField<bool> m_showContourLines;
    caf::PdmField<bool> m_projectLinesOnGeometry;

    caf::PdmField<caf::AppEnum<LineColorMode>> m_lineColorMode;
    caf::PdmField<cvf::Color3f>                m_lineColor;
    caf::PdmField<int>                         m_lineThickness;
};
