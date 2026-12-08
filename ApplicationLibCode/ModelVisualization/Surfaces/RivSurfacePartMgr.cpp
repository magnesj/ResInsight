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

#include "RivSurfacePartMgr.h"

#include "RiaColorTools.h"
#include "RiaPreferences.h"

#include "ContourMap/RigContourMapTopography.h"
#include "Surface/RigRegularSurfaceContourLines.h"
#include "Surface/RigSurface.h"

#include "ProjectDataModel/RimCase.h"
#include "Rim3dView.h"
#include "RimEclipseView.h"
#include "RimRegularLegendConfig.h"
#include "RimSurface.h"
#include "RimSurfaceDisplaySettings.h"
#include "RimSurfaceInView.h"
#include "RimSurfaceInViewCollection.h"
#include "RimSurfaceResultDefinition.h"

#include "RivIntersectionGeometryGeneratorInterface.h"
#include "RivIntersectionHexGridInterface.h"
#include "RivIntersectionResultsColoringTools.h"
#include "RivMeshLinesSourceInfo.h"
#include "RivPartPriority.h"
#include "RivReservoirSurfaceIntersectionSourceInfo.h"
#include "RivScalarMapperUtils.h"
#include "RivSurfaceIntersectionGeometryGenerator.h"

#include "cafEffectGenerator.h"

#include "cvfDrawableGeo.h"
#include "cvfModelBasicList.h"
#include "cvfPart.h"
#include "cvfPrimitiveSet.h"
#include "cvfPrimitiveSetIndexedUInt.h"
#include "cvfPrimitiveSetDirect.h"
#include "cvfRenderStateBlending.h"
#include "cvfScalarMapper.h"
#include "cvfVector3.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RivSurfacePartMgr::RivSurfacePartMgr( RimSurfaceInView* surface, bool nativeOnly )
    : m_surfaceInView( surface )
    , m_useNativePartsOnly( nativeOnly )
{
    CAF_ASSERT( surface );

    if ( !nativeOnly )
    {
        cvf::ref<RivIntersectionHexGridInterface> hexGrid = m_surfaceInView->createHexGridInterface();
        m_intersectionGenerator                           = new RivSurfaceIntersectionGeometryGenerator( m_surfaceInView, hexGrid.p() );
    }

    m_intersectionFacesTextureCoords = new cvf::Vec2fArray;
    m_nativeTrianglesTextureCoords   = new cvf::Vec2fArray;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RivSurfacePartMgr::isNativePartMgr() const
{
    return m_useNativePartsOnly;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::appendNativeGeometryPartsToModel( cvf::ModelBasicList* model, cvf::Transform* scaleTransform )
{
    bool surfaceDataChanged = m_surfaceInView->surface()->surfaceData() != m_usedSurfaceData.p();
    if ( m_nativeTrianglesPart.isNull() || surfaceDataChanged )
    {
        generateNativePartGeometry();
    }

    if ( m_nativeTrianglesPart.notNull() )
    {
        m_nativeTrianglesPart->setTransform( scaleTransform );
        updateNativeSurfaceColors();

        const auto* displaySettings = m_surfaceInView->effectiveDisplaySettings();
        const bool  showSurface     = !displaySettings || displaySettings->showSurface();

        if ( isSurfaceDraped() )
        {
            if ( showSurface )
            {
                if ( auto topography = m_surfaceInView->topography() )
                {
                    if ( m_drapedTrianglesPart.isNull() || m_drapedTopography != topography || m_drapedSourceData.p() != m_usedSurfaceData.p() )
                    {
                        generateDrapedSurface( *topography );
                        m_drapedTopography = topography;
                        m_drapedSourceData = m_usedSurfaceData;
                    }

                    if ( m_drapedTrianglesPart.notNull() )
                    {
                        m_drapedTrianglesPart->setTransform( scaleTransform );
                        updateDrapedSurfaceColors();
                        model->addPart( m_drapedTrianglesPart.p() );
                    }
                }
            }
        }
        else
        {
            if ( showSurface ) model->addPart( m_nativeTrianglesPart.p() );

            if ( showSurface && ( m_nativeMeshLinesPart.isNull() || surfaceDataChanged ) && m_surfaceInView->isMeshLinesEnabled() )
            {
                generateNativeLinesPartGeometry();
            }

            if ( showSurface && m_nativeMeshLinesPart.notNull() )
            {
                m_nativeMeshLinesPart->setTransform( scaleTransform );
                model->addPart( m_nativeMeshLinesPart.p() );
            }
        }

        appendContourLinesToModel( model, scaleTransform );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RivSurfacePartMgr::isSurfaceDraped() const
{
    const auto* settings = m_surfaceInView->effectiveDisplaySettings();
    return settings && settings->projectSurfaceOnGeometry() && m_surfaceInView->surface() && m_surfaceInView->surface()->regularGridData().has_value() &&
           m_surfaceInView->firstAncestorOfType<RimEclipseView>() != nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RivSurfacePartMgr::areContourLinesDraped() const
{
    const auto* settings = m_surfaceInView->effectiveDisplaySettings();
    return settings && settings->projectLinesOnGeometry() && m_surfaceInView->firstAncestorOfType<RimEclipseView>() != nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::generateDrapedSurface( const RigContourMapTopography& topography )
{
    m_drapedTrianglesPart = nullptr;
    m_drapedVertices.clear();
    m_drapedTriangleIndices.clear();
    m_drapedVertexValues.clear();

    auto gridData = m_surfaceInView->surface()->regularGridData();
    if ( !gridData.has_value() || m_usedSurfaceData.isNull() || gridData->nx < 2 || gridData->ny < 2 ) return;

    const int r  = m_surfaceInView->drapeRefinementFactor();
    const int nx = ( gridData->nx - 1 ) * r + 1;
    const int ny = ( gridData->ny - 1 ) * r + 1;

    auto       resultDefinition = m_surfaceInView->surfaceResultDefinition();
    const bool useProperty      = resultDefinition->isChecked();

    std::vector<float> nodeValues;
    if ( useProperty ) nodeValues = m_usedSurfaceData->propertyValues( resultDefinition->propertyName() );
    const bool hasValues = useProperty && nodeValues.size() == static_cast<size_t>( gridData->nx ) * static_cast<size_t>( gridData->ny );

    const double lift = 0.01 * std::min( std::abs( gridData->incrementX ), std::abs( gridData->incrementY ) );

    const double nan = std::numeric_limits<double>::quiet_NaN();
    m_drapedVertices.resize( static_cast<size_t>( nx ) * ny );
    m_drapedVertexValues.assign( m_drapedVertices.size(), nan );
    std::vector<char> valid( m_drapedVertices.size(), 0 );

    for ( int J = 0; J < ny; J++ )
    {
        const int    j0 = std::min( J / r, gridData->ny - 2 );
        const double fy = ( J - j0 * r ) / static_cast<double>( r );

        for ( int I = 0; I < nx; I++ )
        {
            const int    i0 = std::min( I / r, gridData->nx - 2 );
            const double fx = ( I - i0 * r ) / static_cast<double>( r );

            const size_t index = static_cast<size_t>( J ) * nx + I;
            const auto   pos   = RigRegularSurfaceContourLines::nodePosition( *gridData, static_cast<double>( I ) / r, static_cast<double>( J ) / r );
            const auto   z     = topography.elevationAtDomainPos( pos );
            if ( !z.has_value() ) continue;

            m_drapedVertices[index] = cvf::Vec3d( pos.x(), pos.y(), *z + lift );
            valid[index]            = 1;

            if ( hasValues )
            {
                const size_t n00 = static_cast<size_t>( j0 ) * gridData->nx + i0;
                const double v00 = nodeValues[n00];
                const double v10 = nodeValues[n00 + 1];
                const double v01 = nodeValues[n00 + gridData->nx];
                const double v11 = nodeValues[n00 + gridData->nx + 1];

                if ( RigRegularSurfaceContourLines::isUndefined( v00 ) || RigRegularSurfaceContourLines::isUndefined( v10 ) ||
                     RigRegularSurfaceContourLines::isUndefined( v01 ) || RigRegularSurfaceContourLines::isUndefined( v11 ) )
                {
                    valid[index] = 0;
                    continue;
                }

                m_drapedVertexValues[index] = ( 1 - fy ) * ( ( 1 - fx ) * v00 + fx * v10 ) + fy * ( ( 1 - fx ) * v01 + fx * v11 );
            }
        }
    }

    for ( int J = 0; J + 1 < ny; J++ )
    {
        for ( int I = 0; I + 1 < nx; I++ )
        {
            const unsigned v00 = static_cast<unsigned>( J * nx + I );
            const unsigned v10 = v00 + 1;
            const unsigned v01 = v00 + nx;
            const unsigned v11 = v01 + 1;

            if ( !( valid[v00] && valid[v10] && valid[v01] && valid[v11] ) ) continue;

            m_drapedTriangleIndices.insert( m_drapedTriangleIndices.end(), { v00, v10, v11, v00, v11, v01 } );
        }
    }

    if ( m_drapedTriangleIndices.empty() ) return;

    cvf::ref<cvf::Vec3fArray>              cvfVertices = convertToDisplayOffsetVertices( m_drapedVertices );
    cvf::ref<cvf::UIntArray>               cvfIndices  = new cvf::UIntArray( m_drapedTriangleIndices );
    cvf::ref<cvf::PrimitiveSetIndexedUInt> indexSet    = new cvf::PrimitiveSetIndexedUInt( cvf::PT_TRIANGLES );
    indexSet->setIndices( cvfIndices.p() );

    cvf::ref<cvf::DrawableGeo> drawGeo = new cvf::DrawableGeo;
    drawGeo->addPrimitiveSet( indexSet.p() );
    drawGeo->setVertexArray( cvfVertices.p() );
    drawGeo->computeNormals();

    m_drapedTrianglesPart = new cvf::Part();
    m_drapedTrianglesPart->setName( "Draped Reservoir Surface" );
    m_drapedTrianglesPart->setDrawable( drawGeo.p() );
    m_drapedTrianglesPart->setSourceInfo( new RivObjectSourceInfo( m_surfaceInView ) );
    m_drapedTrianglesPart->updateBoundingBox();

    m_drapedTextureCoords = new cvf::Vec2fArray;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::updateDrapedSurfaceColors()
{
    if ( m_drapedTrianglesPart.isNull() ) return;

    const auto [opacityEnabled, surfaceOpacityValue] = m_surfaceInView->surface()->opacity();
    const auto opacityValueToUse                     = opacityEnabled ? surfaceOpacityValue : 1.0f;

    auto resultDefinition = m_surfaceInView->surfaceResultDefinition();
    if ( resultDefinition->isChecked() )
    {
        auto mapper = resultDefinition->legendConfig()->scalarMapper();

        m_drapedTextureCoords->resize( m_drapedVertexValues.size() );
        m_drapedTextureCoords->setAll( cvf::Vec2f( 0.5f, 1.0f ) );
        for ( size_t i = 0; i < m_drapedVertexValues.size(); i++ )
        {
            const double val = m_drapedVertexValues[i];
            if ( std::isfinite( val ) ) m_drapedTextureCoords->set( i, mapper->mapToTextureCoord( val ) );
        }

        const bool disableLighting = true;
        RivScalarMapperUtils::applyTextureResultsToPart( m_drapedTrianglesPart.p(), m_drapedTextureCoords.p(), mapper, 1.0f, caf::FC_NONE, disableLighting );
    }
    else
    {
        caf::SurfaceEffectGenerator surfaceGen( cvf::Color4f( m_surfaceInView->surface()->color(), opacityValueToUse ), caf::PO_1 );
        cvf::ref<cvf::Effect>       eff = surfaceGen.generateCachedEffect();
        if ( opacityEnabled )
        {
            m_drapedTrianglesPart->setPriority( RivPartPriority::PartType::Transparent );
            cvf::ref<cvf::RenderStateBlending> blending = new cvf::RenderStateBlending;
            blending->configureTransparencyBlending();
            eff->setRenderState( blending.p() );
        }
        m_drapedTrianglesPart->setEffect( eff.p() );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RivSurfacePartMgr::isContourLinesEnabled() const
{
    const auto* displaySettings = m_surfaceInView->effectiveDisplaySettings();
    return displaySettings && displaySettings->showContourLines() && m_surfaceInView->surface() &&
           m_surfaceInView->surface()->regularGridData().has_value();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::appendContourLinesToModel( cvf::ModelBasicList* model, cvf::Transform* scaleTransform )
{
    if ( !isContourLinesEnabled() ) return;

    updateContourLineParts();

    for ( auto& part : m_contourLineParts )
    {
        part->setTransform( scaleTransform );
        model->addPart( part.p() );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::updateContourLineParts()
{
    auto surfaceData = m_surfaceInView->surface()->surfaceData();
    auto gridData    = m_surfaceInView->surface()->regularGridData();
    if ( !surfaceData || !gridData.has_value() ) return;

    const auto&  vertices         = surfaceData->vertices();
    const size_t expectedVertices = static_cast<size_t>( gridData->nx ) * static_cast<size_t>( gridData->ny );
    if ( vertices.size() != expectedVertices )
    {
        m_contourLineParts.clear();
        return;
    }

    const auto* displaySettings = m_surfaceInView->effectiveDisplaySettings();

    auto resultDefinition = m_surfaceInView->surfaceResultDefinition();
    const bool useProperty = resultDefinition->isChecked() && resultDefinition->legendConfig() &&
                             !surfaceData->propertyValues( resultDefinition->propertyName() ).empty();

    cvf::ScalarMapper*  mapper = useProperty ? resultDefinition->legendConfig()->scalarMapper() : nullptr;
    std::vector<double> nodeValues;
    std::vector<double> levels;

    if ( useProperty )
    {
        const auto values = surfaceData->propertyValues( resultDefinition->propertyName() );
        nodeValues.assign( values.begin(), values.end() );
        mapper->majorTickValues( &levels );
    }
    else
    {
        nodeValues.reserve( vertices.size() );
        for ( const auto& v : vertices )
        {
            nodeValues.push_back( -v.z() );
        }
        levels = RigRegularSurfaceContourLines::niceLevels( nodeValues, 10 );
    }

    std::vector<double> key = levels;
    key.push_back( useProperty ? 1.0 : 0.0 );
    key.push_back( displaySettings->lineThickness() );
    key.push_back( static_cast<double>( displaySettings->lineColorMode() ) );
    key.push_back( displaySettings->lineColor().r() );
    key.push_back( displaySettings->lineColor().g() );
    key.push_back( displaySettings->lineColor().b() );
    const auto [opacityEnabled, opacity] = m_surfaceInView->surface()->opacity();
    const auto surfaceColor              = m_surfaceInView->surface()->color();
    key.push_back( surfaceColor.r() );
    key.push_back( surfaceColor.g() );
    key.push_back( surfaceColor.b() );

    const bool linesDraped = areContourLinesDraped();
    key.push_back( linesDraped ? 1.0 : 0.0 );

    std::shared_ptr<const RigContourMapTopography> topography;
    if ( linesDraped )
    {
        topography = m_surfaceInView->topography();
        if ( !topography )
        {
            m_contourLineParts.clear();
            return;
        }
    }

    if ( !m_contourLineParts.empty() && m_contourLineSourceData.p() == surfaceData && m_contourLineKey == key && m_contourLineTopography == topography ) return;

    m_contourLineParts.clear();
    m_contourLineSourceData = surfaceData;
    m_contourLineKey        = key;
    m_contourLineTopography = topography;

    std::vector<double> elevations;
    if ( !linesDraped )
    {
        elevations.reserve( vertices.size() );
        for ( const auto& v : vertices )
        {
            elevations.push_back( v.z() );
        }
    }

    const auto contourLevels = RigRegularSurfaceContourLines::create( *gridData, nodeValues, levels, elevations );

    // Line primitives are not affected by polygon offset, so lift the lines clear of the surface instead
    const double lift = 2.0 * 0.01 * std::min( std::abs( gridData->incrementX ), std::abs( gridData->incrementY ) );

    for ( const auto& level : contourLevels )
    {
        if ( level.segments.empty() ) continue;

        std::vector<cvf::Vec3d> points;
        points.reserve( level.segments.size() * 2 );
        for ( const auto& [p0, p1] : level.segments )
        {
            if ( !topography )
            {
                points.emplace_back( p0.x(), p0.y(), p0.z() + lift );
                points.emplace_back( p1.x(), p1.y(), p1.z() + lift );
                continue;
            }

            // The elevation varies at the scale of the topography raster, so follow it at that scale
            const double length   = ( p1 - p0 ).length();
            const int    subCount = std::max( 1, static_cast<int>( std::ceil( length / topography->sampleSpacing() ) ) );

            std::optional<cvf::Vec3d> previous;
            for ( int k = 0; k <= subCount; k++ )
            {
                const auto   xy = p0 + ( p1 - p0 ) * ( static_cast<double>( k ) / subCount );
                const auto   z  = topography->elevationAtDomainPos( cvf::Vec2d( xy.x(), xy.y() ) );
                if ( !z.has_value() )
                {
                    previous.reset();
                    continue;
                }

                const cvf::Vec3d current( xy.x(), xy.y(), *z + lift );
                if ( previous.has_value() )
                {
                    points.push_back( *previous );
                    points.push_back( current );
                }
                previous = current;
            }
        }

        if ( points.empty() ) continue;
        cvf::ref<cvf::Vec3fArray> cvfVertices = convertToDisplayOffsetVertices( points );

        cvf::ref<cvf::PrimitiveSetDirect> primitiveSet = new cvf::PrimitiveSetDirect( cvf::PT_LINES );
        primitiveSet->setStartIndex( 0 );
        primitiveSet->setIndexCount( points.size() );

        cvf::ref<cvf::DrawableGeo> drawGeo = new cvf::DrawableGeo;
        drawGeo->addPrimitiveSet( primitiveSet.p() );
        drawGeo->setVertexArray( cvfVertices.p() );

        cvf::Color3f lineColor = displaySettings->lineColor();
        if ( displaySettings->lineColorMode() == RimSurfaceDisplaySettings::LineColorMode::CONTRAST_TO_SURFACE )
        {
            cvf::Color3f background = useProperty ? cvf::Color3f( mapper->mapToColor( level.value ) ) : surfaceColor;
            lineColor               = RiaColorTools::contrastColor( background );
        }

        caf::MeshEffectGenerator effectGen( lineColor );
        effectGen.setLineWidth( static_cast<float>( displaySettings->lineThickness() ) );

        cvf::ref<cvf::Part> part = new cvf::Part;
        part->setName( "Surface Contour Lines" );
        part->setDrawable( drawGeo.p() );
        part->updateBoundingBox();
        part->setEnableMask( meshFaultBit );
        part->setPriority( RivPartPriority::PartType::MeshLines );
        part->setSourceInfo( new RivMeshLinesSourceInfo( m_surfaceInView ) );
        part->setEffect( effectGen.generateCachedEffect().p() );

        m_contourLineParts.push_back( part );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::updateCellResultColor( int timeStepIndex )
{
    if ( m_intersectionFaces.notNull() )
    {
        RivIntersectionResultsColoringTools::calculateIntersectionResultColors( timeStepIndex,
                                                                                true,
                                                                                m_surfaceInView,
                                                                                m_intersectionGenerator.p(),
                                                                                nullptr,
                                                                                nullptr,
                                                                                m_intersectionFaces.p(),
                                                                                m_intersectionFacesTextureCoords.p() );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::appendIntersectionGeometryPartsToModel( cvf::ModelBasicList* model, cvf::Transform* scaleTransform )
{
    if ( !m_surfaceInView ) return;

    using SurfaceColorMode = RimSurfaceInView::SurfaceColorMode;

    SurfaceColorMode surfaceColorMode = m_surfaceInView->effectiveSurfaceColorMode();

    bool includeCellResults  = ( surfaceColorMode == SurfaceColorMode::BOTH || surfaceColorMode == SurfaceColorMode::RESULT_COLORS );
    bool includeSurfaceColor = ( surfaceColorMode == SurfaceColorMode::BOTH || surfaceColorMode == SurfaceColorMode::SURFACE_COLOR );

    if ( includeCellResults && m_surfaceInView->surface() && m_surfaceInView->surface()->showIntersectionCellResults() &&
         !m_surfaceInView->surfaceResultDefinition()->isChecked() && !isSurfaceDraped() )
    {
        if ( m_intersectionFaces.isNull() )
        {
            generatePartGeometry();
        }

        if ( m_intersectionFaces.notNull() )
        {
            m_intersectionFaces->setTransform( scaleTransform );
            model->addPart( m_intersectionFaces.p() );
        }

        // Mesh Lines

        if ( m_intersectionGridLines.isNull() )
        {
            generatePartGeometry();
        }

        if ( m_intersectionGridLines.notNull() )
        {
            m_intersectionGridLines->setTransform( scaleTransform );
            model->addPart( m_intersectionGridLines.p() );
        }

        if ( m_intersectionFaultGridLines.notNull() )
        {
            m_intersectionFaultGridLines->setTransform( scaleTransform );
            model->addPart( m_intersectionFaultGridLines.p() );
        }
    }

    if ( includeSurfaceColor )
    {
        appendNativeGeometryPartsToModel( model, scaleTransform );
    }
    else
    {
        // Contour lines are shown regardless of the color mode
        if ( m_surfaceInView->surface() && m_surfaceInView->surface()->surfaceData() ) appendContourLinesToModel( model, scaleTransform );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::updateNativeSurfaceColors()
{
    const auto [opacityEnabled, surfaceOpacityValue] = m_surfaceInView->surface()->opacity();
    const auto opacityValueToUse                     = opacityEnabled ? surfaceOpacityValue : 1.0f;

    if ( m_surfaceInView->surfaceResultDefinition()->isChecked() )
    {
        if ( m_usedSurfaceData.isNull() ) generateNativePartGeometry();

        auto mapper = m_surfaceInView->surfaceResultDefinition()->legendConfig()->scalarMapper();

        if ( m_usedSurfaceData.notNull() )
        {
            QString propertyName = m_surfaceInView->surfaceResultDefinition()->propertyName();
            auto    values       = m_usedSurfaceData->propertyValues( propertyName );

            const std::vector<cvf::Vec3d>& vertices = m_usedSurfaceData->vertices();

            m_nativeTrianglesTextureCoords->resize( vertices.size() );
            m_nativeTrianglesTextureCoords->setAll( cvf::Vec2f( 0.5f, 1.0f ) );
            for ( size_t i = 0; i < values.size(); i++ )
            {
                const double val = values[i];
                if ( val < std::numeric_limits<double>::infinity() && val == val )
                {
                    m_nativeTrianglesTextureCoords->set( i, mapper->mapToTextureCoord( val ) );
                }
            }

            float effectiveOpacityLevel = 1.0;
            bool  disableLighting       = true; // always disable lighting for now, as it doesn't look good

            RivScalarMapperUtils::applyTextureResultsToPart( m_nativeTrianglesPart.p(),
                                                             m_nativeTrianglesTextureCoords.p(),
                                                             mapper,
                                                             effectiveOpacityLevel,
                                                             caf::FC_NONE,
                                                             disableLighting );
        }
    }
    else
    {
        const auto                  color = cvf::Color4f( m_surfaceInView->surface()->color(), opacityValueToUse );
        caf::SurfaceEffectGenerator surfaceGenBehind( color, caf::PO_POS_LARGE );

        cvf::ref<cvf::Effect> effBehind = surfaceGenBehind.generateCachedEffect();
        if ( m_nativeTrianglesPart.notNull() )
        {
            if ( opacityEnabled )
            {
                m_nativeTrianglesPart->setPriority( RivPartPriority::PartType::Transparent );
                cvf::ref<cvf::RenderStateBlending> blending = new cvf::RenderStateBlending;
                blending->configureTransparencyBlending();
                effBehind->setRenderState( blending.p() );
            }

            m_nativeTrianglesPart->setEffect( effBehind.p() );
        }
    }

    if ( m_intersectionFaces.notNull() )
    {
        caf::SurfaceEffectGenerator surfaceGen( cvf::Color4f( m_surfaceInView->surface()->color(), opacityValueToUse ), caf::PO_1 );
        cvf::ref<cvf::Effect>       eff = surfaceGen.generateCachedEffect();
        if ( opacityEnabled )
        {
            m_intersectionFaces->setPriority( RivPartPriority::PartType::Transparent );
            cvf::ref<cvf::RenderStateBlending> blending = new cvf::RenderStateBlending;
            blending->configureTransparencyBlending();
            eff->setRenderState( blending.p() );
        }

        m_intersectionFaces->setEffect( eff.p() );
    }

    // Update mesh colors as well, in case of change

    RiaPreferences* prefs = RiaPreferences::current();

    if ( m_intersectionGridLines.notNull() )
    {
        cvf::ref<cvf::Effect>    eff;
        caf::MeshEffectGenerator CrossSectionEffGen( prefs->defaultGridLineColors() );
        eff = CrossSectionEffGen.generateCachedEffect();

        m_intersectionGridLines->setEffect( eff.p() );
    }

    if ( m_intersectionFaultGridLines.notNull() )
    {
        cvf::ref<cvf::Effect>    eff;
        caf::MeshEffectGenerator CrossSectionEffGen( prefs->defaultFaultGridLineColors() );
        eff = CrossSectionEffGen.generateCachedEffect();

        m_intersectionFaultGridLines->setEffect( eff.p() );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString RivSurfacePartMgr::resultInfoText( Rim3dView* view, uint hitPart, cvf::Vec3d hitPoint )
{
    QString retval;

    if ( m_surfaceInView->surfaceResultDefinition()->isChecked() && isSurfaceDraped() && m_drapedTrianglesPart.notNull() )
    {
        const size_t indIndex = static_cast<size_t>( hitPart ) * 3;
        if ( m_drapedTriangleIndices.size() <= indIndex + 2 ) return "";

        double bestDistance = std::numeric_limits<double>::infinity();
        double resultValue  = std::numeric_limits<double>::quiet_NaN();
        for ( size_t k = 0; k < 3; k++ )
        {
            const unsigned vertexIndex = m_drapedTriangleIndices[indIndex + k];
            const double   distance    = m_drapedVertices[vertexIndex].pointDistance( hitPoint );
            if ( distance < bestDistance )
            {
                bestDistance = distance;
                resultValue  = m_drapedVertexValues[vertexIndex];
            }
        }

        retval += QString( "%1 : %2\n\n" ).arg( m_surfaceInView->surfaceResultDefinition()->propertyName() ).arg( resultValue );
        return retval;
    }

    if ( m_surfaceInView->surfaceResultDefinition()->isChecked() )
    {
        const auto& values = m_usedSurfaceData->propertyValues( m_surfaceInView->surfaceResultDefinition()->propertyName() );
        if ( values.empty() ) return "";

        const auto& ind  = m_usedSurfaceData->triangleIndices();
        const auto& vert = m_usedSurfaceData->vertices();

        size_t indIndex = (size_t)( hitPart * 3 );

        // find closest triangle corner point to hit point and show that value
        if ( ind.size() > ( indIndex + 2 ) )
        {
            uint vertIndex1 = ind[indIndex];
            uint vertIndex2 = ind[indIndex + 1];
            uint vertIndex3 = ind[indIndex + 2];

            double dist1 = vert[vertIndex1].pointDistance( hitPoint );
            double dist2 = vert[vertIndex2].pointDistance( hitPoint );
            double dist3 = vert[vertIndex3].pointDistance( hitPoint );

            double resultValue = -1.0;
            if ( vertIndex1 < values.size() ) resultValue = values[vertIndex1];
            if ( dist2 < dist1 && vertIndex2 < values.size() ) resultValue = values[vertIndex2];
            if ( ( dist3 < dist1 ) && ( dist3 < dist2 ) && vertIndex3 < values.size() ) resultValue = values[vertIndex3];

            retval += QString( "%1 : %2\n\n" ).arg( m_surfaceInView->surfaceResultDefinition()->propertyName() ).arg( resultValue );
        }
    }
    return retval;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const RivIntersectionGeometryGeneratorInterface* RivSurfacePartMgr::intersectionGeometryGenerator() const
{
    if ( m_intersectionGenerator.notNull() ) return m_intersectionGenerator.p();

    return nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::generatePartGeometry()
{
    if ( m_intersectionGenerator.isNull() ) return;

    bool useBufferObjects = true;
    // Surface geometry
    {
        cvf::ref<cvf::DrawableGeo> geo = m_intersectionGenerator->generateSurface();
        if ( geo.notNull() )
        {
            geo->computeNormals();

            if ( useBufferObjects )
            {
                geo->setRenderMode( cvf::DrawableGeo::BUFFER_OBJECT );
            }

            cvf::ref<cvf::Part> part = new cvf::Part;
            part->setName( "Intersected Reservoir Surface" );
            part->setDrawable( geo.p() );

            // Set mapping from triangle face index to cell index
            cvf::ref<RivReservoirSurfaceIntersectionSourceInfo> si =
                new RivReservoirSurfaceIntersectionSourceInfo( m_intersectionGenerator.p() );
            part->setSourceInfo( si.p() );

            part->updateBoundingBox();
            part->setEnableMask( intersectionCellFaceBit );
            part->setPriority( RivPartPriority::PartType::Intersection );

            m_intersectionFaces = part;
        }
    }

    // Cell Mesh geometry
    {
        cvf::ref<cvf::DrawableGeo> geoMesh = m_intersectionGenerator->createMeshDrawable();
        if ( geoMesh.notNull() )
        {
            if ( useBufferObjects )
            {
                geoMesh->setRenderMode( cvf::DrawableGeo::BUFFER_OBJECT );
            }

            cvf::ref<cvf::Part> part = new cvf::Part;
            part->setName( "Surface intersection mesh" );
            part->setDrawable( geoMesh.p() );

            part->updateBoundingBox();
            part->setEnableMask( intersectionCellMeshBit );
            part->setPriority( RivPartPriority::PartType::MeshLines );

            part->setSourceInfo( new RivMeshLinesSourceInfo( m_surfaceInView ) );

            m_intersectionGridLines = part;
        }
    }

    // Fault Mesh geometry
    {
        cvf::ref<cvf::DrawableGeo> geoMesh = m_intersectionGenerator->createFaultMeshDrawable();
        if ( geoMesh.notNull() )
        {
            if ( useBufferObjects )
            {
                geoMesh->setRenderMode( cvf::DrawableGeo::BUFFER_OBJECT );
            }

            cvf::ref<cvf::Part> part = new cvf::Part;
            part->setName( "Surface fault mesh" );
            part->setDrawable( geoMesh.p() );

            part->updateBoundingBox();
            part->setEnableMask( intersectionFaultMeshBit );
            part->setPriority( RivPartPriority::PartType::FaultMeshLines );

            part->setSourceInfo( new RivMeshLinesSourceInfo( m_surfaceInView ) );

            m_intersectionFaultGridLines = part;
        }
    }

    updateNativeSurfaceColors();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
cvf::ref<cvf::Vec3fArray> RivSurfacePartMgr::convertToDisplayOffsetVertices( const std::vector<cvf::Vec3d>& vertices ) const
{
    cvf::Vec3d displayModOffset( 0, 0, 0 );

    auto view = m_surfaceInView->firstAncestorOrThisOfType<Rim3dView>();
    if ( view )
    {
        auto ownerCase = view->ownerCase();
        if ( ownerCase ) displayModOffset = ownerCase->displayModelOffset();
    }

    cvf::ref<cvf::Vec3fArray> cvfVertices = new cvf::Vec3fArray( vertices.size() );
    for ( size_t i = 0; i < vertices.size(); ++i )
    {
        ( *cvfVertices )[i] = cvf::Vec3f( vertices[i] - displayModOffset );
    }

    return cvfVertices;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::generateNativePartGeometry()
{
    m_usedSurfaceData = m_surfaceInView->surface()->surfaceData();
    if ( m_usedSurfaceData.isNull() )
    {
        m_nativeTrianglesPart = nullptr;
        return;
    }

    const std::vector<cvf::Vec3d>& vertices = m_usedSurfaceData->vertices();
    if ( vertices.empty() ) return;

    cvf::ref<cvf::Vec3fArray> cvfVertices = convertToDisplayOffsetVertices( vertices );

    const std::vector<unsigned>&           triangleIndices = m_usedSurfaceData->triangleIndices();
    cvf::ref<cvf::UIntArray>               cvfIndices      = new cvf::UIntArray( triangleIndices );
    cvf::ref<cvf::PrimitiveSetIndexedUInt> indexSet        = new cvf::PrimitiveSetIndexedUInt( cvf::PT_TRIANGLES );
    indexSet->setIndices( cvfIndices.p() );

    cvf::ref<cvf::DrawableGeo> drawGeo = new cvf::DrawableGeo;
    drawGeo->addPrimitiveSet( indexSet.p() );
    drawGeo->setVertexArray( cvfVertices.p() );
    drawGeo->computeNormals();

    cvf::ref<RivObjectSourceInfo> objectSourceInfo = new RivObjectSourceInfo( m_surfaceInView );

    m_nativeTrianglesPart = new cvf::Part();
    m_nativeTrianglesPart->setName( "Native Reservoir Surface" );
    m_nativeTrianglesPart->setDrawable( drawGeo.p() );
    m_nativeTrianglesPart->setSourceInfo( objectSourceInfo.p() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<unsigned> RivSurfacePartMgr::createLineIndicesFromTriangleIndices( const std::vector<unsigned>& triangleIndices )
{
    // Each triangle creates 3 lines, each line needs 2 indices
    std::vector<unsigned> lineIndices;
    lineIndices.reserve( triangleIndices.size() * 2 );

    for ( size_t i = 0; i < triangleIndices.size(); i += 3 )
    {
        int v0 = triangleIndices[i];
        int v1 = triangleIndices[i + 1];
        int v2 = triangleIndices[i + 2];

        // Add three edges of the triangle
        lineIndices.push_back( v0 );
        lineIndices.push_back( v1 );

        lineIndices.push_back( v1 );
        lineIndices.push_back( v2 );

        lineIndices.push_back( v2 );
        lineIndices.push_back( v0 );
    }

    return lineIndices;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RivSurfacePartMgr::generateNativeLinesPartGeometry()
{
    m_usedSurfaceData = m_surfaceInView->surface()->surfaceData();
    if ( m_usedSurfaceData.isNull() )
    {
        m_nativeMeshLinesPart = nullptr;
        return;
    }
    const std::vector<cvf::Vec3d>& vertices = m_usedSurfaceData->vertices();
    if ( vertices.empty() ) return;

    cvf::ref<cvf::Vec3fArray> cvfVertices = convertToDisplayOffsetVertices( vertices );

    const std::vector<unsigned>& triangleIndices = m_usedSurfaceData->triangleIndices();

    std::vector<unsigned>    lineIndices = createLineIndicesFromTriangleIndices( triangleIndices );
    cvf::ref<cvf::UIntArray> cvfIndices  = new cvf::UIntArray( lineIndices );

    cvf::ref<cvf::PrimitiveSetIndexedUInt> indexSet = new cvf::PrimitiveSetIndexedUInt( cvf::PT_LINES );
    indexSet->setIndices( cvfIndices.p() );

    cvf::ref<cvf::DrawableGeo> drawGeo = new cvf::DrawableGeo;
    drawGeo->addPrimitiveSet( indexSet.p() );
    drawGeo->setVertexArray( cvfVertices.p() );
    drawGeo->computeNormals();

    m_nativeMeshLinesPart = new cvf::Part;
    m_nativeMeshLinesPart->setName( "Mesh" );
    m_nativeMeshLinesPart->setDrawable( drawGeo.p() );

    m_nativeMeshLinesPart->updateBoundingBox();
    m_nativeMeshLinesPart->setEnableMask( meshFaultBit );
    m_nativeMeshLinesPart->setPriority( RivPartPriority::PartType::MeshLines );

    m_nativeMeshLinesPart->setSourceInfo( new RivMeshLinesSourceInfo( m_surfaceInView ) );

    caf::MeshEffectGenerator lineEffGen( cvf::Color3::BLACK );
    lineEffGen.setLineWidth( 1.0f );
    cvf::ref<cvf::Effect> eff = lineEffGen.generateCachedEffect();
    m_nativeMeshLinesPart->setEffect( eff.p() );
}
