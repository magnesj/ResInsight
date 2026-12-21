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

#include "RimStatisticsContourMap_obsolete.h"

#include "RiaLogging.h"
#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"

#include <QStringList>

RIA_PDM_RegisterObsoleteFields( RimStatisticsContourMap, RimStatisticsContourMap_obsolete, "2026.09" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimStatisticsContourMap_obsolete::RimStatisticsContourMap_obsolete( RimStatisticsContourMap& owner )
    : caf::PdmObsoleteFields<RimStatisticsContourMap>( owner )
{
    CAF_PDM_InitObsoleteField( owner, &m_enableFormationFilter, "EnableFormationFilter", false );
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_selectedFormations, "Formations" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimStatisticsContourMap_obsolete::propagate( RimStatisticsContourMap& owner, const caf::PdmReadContext& context )
{
    // Formation filter removed in 2026.09.1 in favor of ensemble data filters (#14710).
    bool hasObsoleteFormationFilter = m_enableFormationFilter() || !m_selectedFormations().empty();
    if ( !hasObsoleteFormationFilter || !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2026.09.1" ) ) return;

    QString formations = QStringList( m_selectedFormations().begin(), m_selectedFormations().end() ).join( ", " );
    QString message    = QString( "Ensemble contour map '%1' had a formation filter selection ('%2') from an older "
                                  "ResInsight version. The built-in formation filter has been removed and is no "
                                  "longer applied. Use an ensemble data filter on formation names instead." )
                          .arg( owner.name() )
                          .arg( formations );
    RiaLogging::warning( message.toStdString() );
}
