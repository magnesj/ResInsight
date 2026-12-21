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

#include "RimMainPlotCollection_obsolete.h"

#include "RiaObsoleteFieldMacros.h"
#include "Summary/RiaSummaryDefines.h"

#include "RimSummaryCrossPlotCollection.h"
#include "RimSummaryCurve.h"
#include "RimSummaryMultiPlot.h"
#include "RimSummaryMultiPlotCollection.h"
#include "RimSummaryPlot.h"
#include "RimSummaryPlotCollection.h"

#include <limits>

RIA_PDM_RegisterObsoleteFields( RimMainPlotCollection, RimMainPlotCollection_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimMainPlotCollection_obsolete::RimMainPlotCollection_obsolete( RimMainPlotCollection& owner )
    : caf::PdmObsoleteFields<RimMainPlotCollection>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_summaryCrossPlotCollection, "SummaryCrossPlotCollection" );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_summaryPlotCollection, "SummaryPlotCollection" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimMainPlotCollection_obsolete::restructure( RimMainPlotCollection& owner )
{
    if ( !owner.m_summaryMultiPlotCollection ) return;

    if ( m_summaryPlotCollection )
    {
        for ( auto singlePlot : m_summaryPlotCollection->plots() )
        {
            m_summaryPlotCollection->removePlot( singlePlot );

            auto* summaryMultiPlot = new RimSummaryMultiPlot;
            summaryMultiPlot->setColumnCount( RiaDefines::ColumnCount::COLUMNS_1 );
            summaryMultiPlot->setRowCount( RiaDefines::RowCount::ROWS_1 );
            summaryMultiPlot->dockAsPlotWindow();

            if ( !singlePlot->autoPlotTitle() )
            {
                // Move settings from the single summary plot to the multi plot, and disable auto titles
                summaryMultiPlot->setAutoPlotTitle( false );
                summaryMultiPlot->setAutoSubPlotTitle( false );
                summaryMultiPlot->setMultiPlotTitleVisible( true );
                summaryMultiPlot->setMultiPlotTitle( singlePlot->description() );

                singlePlot->setPlotTitleVisible( false );
                singlePlot->setDescription( "" );
            }

            owner.m_summaryMultiPlotCollection->addSummaryMultiPlot( summaryMultiPlot );

            singlePlot->removeWindowFromDock();

            summaryMultiPlot->startBatchAddOperation();
            summaryMultiPlot->addPlot( singlePlot );
            singlePlot->setShowWindow( true );
            summaryMultiPlot->endBatchAddOperation();
        }
    }

    // Move cross plots into summary plot collection
    if ( m_summaryCrossPlotCollection )
    {
        for ( auto crossPlot : m_summaryCrossPlotCollection->plots() )
        {
            m_summaryCrossPlotCollection->removePlot( crossPlot );

            auto* summaryMultiPlot = new RimSummaryMultiPlot;
            summaryMultiPlot->setMultiPlotTitle( QString( "Multi Plot %1" ).arg( owner.m_summaryMultiPlotCollection->multiPlots().size() + 1 ) );
            summaryMultiPlot->dockAsPlotWindow();
            owner.m_summaryMultiPlotCollection->addSummaryMultiPlot( summaryMultiPlot );

            // We want to convert RimSummaryCrossPlot into a RimSummaryPlot. The cross plot is derived from RimSummaryPlot, but we need to
            // create a new RimSummaryPlot to be able to store the PDM object as a RimSummaryPlot instead of RimSummaryCrossPlot
            auto summaryPlot = new RimSummaryPlot;
            summaryMultiPlot->addPlot( summaryPlot );

            for ( auto curve : crossPlot->allCurves() )
            {
                crossPlot->removeCurve( curve );
                summaryPlot->addCurveNoUpdate( curve, false );
            }

            m_plotsFromCrossPlots.push_back( summaryPlot );

            delete crossPlot;
        }
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimMainPlotCollection_obsolete::propagate( RimMainPlotCollection& owner, const caf::PdmReadContext& context )
{
    // The axis assignment depends on the pointers in the curves, which are resolved after restructure()
    for ( auto summaryPlot : m_plotsFromCrossPlots )
    {
        if ( !summaryPlot ) continue;

        // Detach all curves first, as the axis assignment of each curve depends on the curves already in the plot
        const auto curves = summaryPlot->allCurves();
        for ( auto curve : curves )
        {
            summaryPlot->removeCurve( curve );
        }

        for ( auto curve : curves )
        {
            if ( curve->summaryCaseX() != nullptr ) curve->setAxisTypeX( RiaDefines::HorizontalAxisType::SUMMARY_VECTOR );

            summaryPlot->insertCurve( curve, std::numeric_limits<size_t>::max() );
            summaryPlot->findOrAssignPlotAxisX( curve );
        }
    }

    m_plotsFromCrossPlots.clear();
}
