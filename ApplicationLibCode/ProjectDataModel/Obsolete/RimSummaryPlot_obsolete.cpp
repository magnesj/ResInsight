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

#include "RimSummaryPlot_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"
#include "RimPlotAxisProperties.h"
#include "RimSummaryTimeAxisProperties.h"

#include "RiuPlotAxis.h"

#include "cafPdmDefaultObjectFactory.h"

RIA_PDM_RegisterObsoleteFields( RimSummaryPlot, RimSummaryPlot_obsolete, "2021.10" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimSummaryPlot_obsolete::RimSummaryPlot_obsolete( RimSummaryPlot& owner )
    : caf::PdmObsoleteFields<RimSummaryPlot>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_leftYAxisProperties, "LeftYAxisProperties" );
    m_leftYAxisProperties = new RimPlotAxisProperties;

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_rightYAxisProperties, "RightYAxisProperties" );
    m_rightYAxisProperties = new RimPlotAxisProperties;

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_bottomAxisProperties, "BottomAxisProperties" );
    m_bottomAxisProperties = new RimPlotAxisProperties;

    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_timeAxisProperties, "TimeAxisProperties" );
    m_timeAxisProperties = new RimSummaryTimeAxisProperties;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimSummaryPlot_obsolete::propagate( RimSummaryPlot& owner, const caf::PdmReadContext& context )
{
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2021.10.2" ) ) return;

    auto copyAxis = [&owner]( RiuPlotAxis axis, auto sourceObject )
    {
        if ( !sourceObject ) return;

        auto axisProperties = owner.axisPropertiesForPlotAxis( axis );
        if ( axisProperties )
        {
            QString data = sourceObject->writeObjectToXmlString();

            // This operation will overwrite the plot axis side, default is left
            axisProperties->readObjectFromXmlString( data, caf::PdmDefaultObjectFactory::instance() );

            auto plotAxisProperties = dynamic_cast<RimPlotAxisProperties*>( axisProperties );
            if ( plotAxisProperties )
            {
                // Reset the plot axis for the axis property
                plotAxisProperties->setNameAndAxis( axisProperties->objectName(), axisProperties->axisTitleText(), axis.axis(), 0 );
            }
        }
    };

    copyAxis( RiuPlotAxis::defaultLeft(), m_leftYAxisProperties.value() );
    copyAxis( RiuPlotAxis::defaultRight(), m_rightYAxisProperties.value() );
    copyAxis( RiuPlotAxis::defaultBottomForSummaryVectors(), m_bottomAxisProperties.value() );
    copyAxis( RiuPlotAxis::defaultBottom(), m_timeAxisProperties.value() );
}
