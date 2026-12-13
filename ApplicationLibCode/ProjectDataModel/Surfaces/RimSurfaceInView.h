/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2020-     Equinor ASA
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

#include "RimIntersection.h"

#include "cafAppEnum.h"
#include "cafPdmChildField.h"
#include "cafPdmField.h"
#include "cafPdmObject.h"
#include "cafPdmProxyValueField.h"
#include "cafPdmPtrField.h"

#include "cvfObject.h"
#include "cvfArray.h"

#include <memory>
#include <vector>

class RigContourMapTopography;
class RigMainGrid;
class RigSurface;
class RimSurface;
class RimSurfaceDisplaySettings;
class RimSurfaceResultDefinition;
class RivSurfacePartMgr;
class RivIntersectionHexGridInterface;
class RiuViewer;

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
class RimSurfaceInView : public RimIntersection
{
    CAF_PDM_HEADER_INIT;

public:
    enum class SurfaceColorMode
    {
        DEFAULT,
        BOTH,
        SURFACE_COLOR,
        RESULT_COLORS
    };

public:
    RimSurfaceInView();
    ~RimSurfaceInView() override;

    QString     name() const override;
    RimSurface* surface() const;
    void        setSurface( RimSurface* surf );

    SurfaceColorMode surfaceColorMode() const;
    SurfaceColorMode effectiveSurfaceColorMode() const;

    bool                        isNativeSurfaceResultsActive() const;
    RimSurfaceResultDefinition* surfaceResultDefinition();

    void                                             clearGeometry();
    RivSurfacePartMgr*                               surfacePartMgr();
    RivSurfacePartMgr*                               nativeSurfacePartMgr();
    const RivIntersectionGeometryGeneratorInterface* intersectionGeometryGenerator() const override;

    void loadDataAndUpdate( int timeStep );

    void updateLegendRangesTextAndVisibility( RiuViewer* nativeOrOverrideViewer, bool isUsingOverrideViewer );

    void setMeshLinesEnabled( bool meshLinesEnabled );
    bool isMeshLinesEnabled() const;

    bool                             useCollectionSettings() const;
    void                             setUseCollectionSettings( bool useCollectionSettings );
    RimSurfaceDisplaySettings*       displaySettings() const;
    const RimSurfaceDisplaySettings* effectiveDisplaySettings() const;

    // Elevation of the top of the visible geometry under this surface, for draping. Null when the surface is not
    // regular, is not shown in an Eclipse view, or when nothing is visible to drape on. Cached until the visible
    // geometry or the surface changes.
    std::shared_ptr<const RigContourMapTopography> topography();

    // How much finer than the regular grid of the surface the drape is sampled
    int drapeRefinementFactor() const;

protected:
private:
    RimIntersectionResultsDefinitionCollection* findSeparateResultsCollection() override;

    caf::PdmFieldHandle* userDescriptionField() override;
    void fieldChangedByUi( const caf::PdmFieldHandle* changedField, const QVariant& oldValue, const QVariant& newValue ) override;
    void defineUiOrdering( QString uiConfigName, caf::PdmUiOrdering& uiOrdering ) override;
    void defineUiTreeOrdering( caf::PdmUiTreeOrdering& uiTreeOrdering, QString uiConfigName = "" ) override;

    caf::PdmProxyValueField<QString> m_name;
    caf::PdmPtrField<RimSurface*>    m_surface;
    caf::PdmField<bool>              m_showMeshLines;

    caf::PdmField<caf::AppEnum<SurfaceColorMode>> m_surfaceColorMode;

    caf::PdmChildField<RimSurfaceResultDefinition*> m_resultDefinition;

    caf::PdmField<bool>                          m_useCollectionSettings;
    caf::PdmChildField<RimSurfaceDisplaySettings*> m_displaySettings;

    cvf::ref<RivSurfacePartMgr> m_surfacePartMgr;

    std::shared_ptr<const RigContourMapTopography> m_topography;
    const RigMainGrid*                             m_topographyMainGrid = nullptr;
    cvf::ref<cvf::UByteArray>                      m_topographyCellVisibility;
    std::vector<RigSurface*>                       m_topographySurfaces;
    cvf::ref<RigSurface>                           m_topographySurfaceData;
    int                                            m_topographyRefinement = 0;
};
