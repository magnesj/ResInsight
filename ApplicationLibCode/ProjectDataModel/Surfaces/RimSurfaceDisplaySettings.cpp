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

#include "RimSurfaceDisplaySettings.h"

#include "Rim3dView.h"
#include "RimEclipseView.h"
#include "RimSurfaceInView.h"
#include "RimSurfaceInViewCollection.h"

#include "cafPdmFieldScriptingCapability.h"
#include "cafPdmObjectScriptingCapability.h"

namespace caf
{
template <>
void caf::AppEnum<RimSurfaceDisplaySettings::LineColorMode>::setUp()
{
    addItem( RimSurfaceDisplaySettings::LineColorMode::CONTRAST_TO_SURFACE, "CONTRAST_TO_SURFACE", "Contrast to Surface" );
    addItem( RimSurfaceDisplaySettings::LineColorMode::SINGLE_COLOR, "SINGLE_COLOR", "Single Color" );
    setDefault( RimSurfaceDisplaySettings::LineColorMode::CONTRAST_TO_SURFACE );
}
} // namespace caf

CAF_PDM_SOURCE_INIT( RimSurfaceDisplaySettings, "SurfaceDisplaySettings" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimSurfaceDisplaySettings::RimSurfaceDisplaySettings()
{
    CAF_PDM_InitScriptableObject( "Surface Display Settings", "", "", "" );

    CAF_PDM_InitScriptableField( &m_showSurface, "ShowSurface", true, "Show Surface" );

    CAF_PDM_InitScriptableField( &m_projectSurfaceOnGeometry, "ProjectSurfaceOnGeometry", false, "Project Surface on Geometry" );
    m_projectSurfaceOnGeometry.uiCapability()->setUiToolTip(
        "Drape the surface on the top of the visible geometry instead of showing it at its own depth." );

    CAF_PDM_InitScriptableField( &m_showContourLines, "ShowContourLines", false, "Show Contour Lines" );

    CAF_PDM_InitScriptableField( &m_projectLinesOnGeometry, "ProjectLinesOnGeometry", false, "Project Lines on Geometry" );
    m_projectLinesOnGeometry.uiCapability()->setUiToolTip(
        "Drape the contour lines on the top of the visible geometry instead of showing them at the surface depth." );

    CAF_PDM_InitScriptableField( &m_lineColorMode, "LineColorMode", caf::AppEnum<LineColorMode>( LineColorMode::CONTRAST_TO_SURFACE ), "Line Color Mode" );
    m_lineColorMode.uiCapability()->setUiToolTip( "Contrast to Surface gives every contour level a color contrasting the surface color at that level." );

    CAF_PDM_InitScriptableField( &m_lineColor, "LineColor", cvf::Color3f( cvf::Color3f::BLACK ), "Line Color" );

    CAF_PDM_InitScriptableField( &m_lineThickness, "LineThickness", 1, "Line Thickness" );
    m_lineThickness.setRange( 1, 10 );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::showSurface() const
{
    return m_showSurface();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::projectSurfaceOnGeometry() const
{
    return m_projectSurfaceOnGeometry();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::showContourLines() const
{
    return m_showContourLines();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::projectLinesOnGeometry() const
{
    return m_projectLinesOnGeometry();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimSurfaceDisplaySettings::LineColorMode RimSurfaceDisplaySettings::lineColorMode() const
{
    return m_lineColorMode();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
cvf::Color3f RimSurfaceDisplaySettings::lineColor() const
{
    return m_lineColor();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int RimSurfaceDisplaySettings::lineThickness() const
{
    return m_lineThickness();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::setShowSurface( bool show )
{
    m_showSurface = show;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::setShowContourLines( bool show )
{
    m_showContourLines = show;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::setProjectSurfaceOnGeometry( bool project )
{
    m_projectSurfaceOnGeometry = project;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::setProjectLinesOnGeometry( bool project )
{
    m_projectLinesOnGeometry = project;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::isDrapingAvailable() const
{
    return firstAncestorOfType<RimEclipseView>() != nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimSurfaceDisplaySettings::isReadOnlyBecauseOfCollection() const
{
    auto surfaceInView = firstAncestorOfType<RimSurfaceInView>();
    return surfaceInView && surfaceInView->useCollectionSettings();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::defineUiOrdering( QString uiConfigName, caf::PdmUiOrdering& uiOrdering )
{
    const bool readOnly = isReadOnlyBecauseOfCollection();

    caf::PdmUiGroup* surfaceGroup = uiOrdering.addNewGroup( "Surface" );
    surfaceGroup->add( &m_showSurface );
    m_showSurface.uiCapability()->setUiReadOnly( readOnly );

    if ( isDrapingAvailable() )
    {
        surfaceGroup->add( &m_projectSurfaceOnGeometry );
        m_projectSurfaceOnGeometry.uiCapability()->setUiReadOnly( readOnly || !m_showSurface() );
    }

    caf::PdmUiGroup* contourLineGroup = uiOrdering.addNewGroup( "Contour Lines" );
    contourLineGroup->add( &m_showContourLines );
    m_showContourLines.uiCapability()->setUiReadOnly( readOnly );

    if ( isDrapingAvailable() )
    {
        contourLineGroup->add( &m_projectLinesOnGeometry );
    }

    contourLineGroup->add( &m_lineColorMode );
    if ( m_lineColorMode() == LineColorMode::SINGLE_COLOR )
    {
        contourLineGroup->add( &m_lineColor );
    }
    contourLineGroup->add( &m_lineThickness );

    // The toggle itself stays editable, everything it controls does not
    const bool linesDisabled = readOnly || !m_showContourLines();
    m_projectLinesOnGeometry.uiCapability()->setUiReadOnly( linesDisabled );
    m_lineColorMode.uiCapability()->setUiReadOnly( linesDisabled );
    m_lineColor.uiCapability()->setUiReadOnly( linesDisabled );
    m_lineThickness.uiCapability()->setUiReadOnly( linesDisabled );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSurfaceDisplaySettings::fieldChangedByUi( const caf::PdmFieldHandle* changedField, const QVariant& oldValue, const QVariant& newValue )
{
    if ( auto surfaceInView = firstAncestorOfType<RimSurfaceInView>() )
    {
        surfaceInView->clearGeometry();
    }
    else if ( auto collection = firstAncestorOfType<RimSurfaceInViewCollection>() )
    {
        collection->clearGeometry();
    }

    if ( changedField == &m_showSurface || changedField == &m_showContourLines || changedField == &m_lineColorMode )
    {
        updateConnectedEditors();
    }

    if ( auto view = firstAncestorOrThisOfType<Rim3dView>() )
    {
        view->scheduleCreateDisplayModelAndRedraw();
    }
}
