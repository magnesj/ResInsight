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

#include "RimEclipseStatisticsCase_obsolete.h"

#include "RiaObsoleteFieldMacros.h"
#include "RiaResultNames.h"

#include "RimReservoirGridEnsembleBase.h"

RIA_PDM_RegisterObsoleteFields( RimEclipseStatisticsCase, RimEclipseStatisticsCase_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimEclipseStatisticsCase_obsolete::RimEclipseStatisticsCase_obsolete( RimEclipseStatisticsCase& owner )
    : caf::PdmObsoleteFields<RimEclipseStatisticsCase>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellDataSourceCase, "WellDataSourceCase" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimEclipseStatisticsCase_obsolete::propagate( RimEclipseStatisticsCase& owner, const caf::PdmReadContext& context )
{
    if ( m_wellDataSourceCase().isEmpty() || m_wellDataSourceCase() == RiaResultNames::undefinedResultName() ) return;

    if ( auto* ensemble = owner.gridEnsembleBase() )
    {
        for ( auto* sourceCase : ensemble->sourceCases() )
        {
            if ( sourceCase->caseUserDescription() == m_wellDataSourceCase() )
            {
                owner.m_wellDataSourceCase = sourceCase;
                break;
            }
        }
    }
}
