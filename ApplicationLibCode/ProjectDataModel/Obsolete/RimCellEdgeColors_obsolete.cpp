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

#include "RimCellEdgeColors_obsolete.h"

#include "RiaObsoleteFieldMacros.h"
#include "RiaResultNames.h"

#include "RimEclipseCellColors.h"

RIA_PDM_RegisterObsoleteFields( RimCellEdgeColors, RimCellEdgeColors_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimCellEdgeColors_obsolete::RimCellEdgeColors_obsolete( RimCellEdgeColors& owner )
    : caf::PdmObsoleteFields<RimCellEdgeColors>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_singleVarEdgeResultColors, "SingleVarEdgeResult" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimCellEdgeColors_obsolete::propagate( RimCellEdgeColors& owner, const caf::PdmReadContext& context )
{
    RimEclipseCellColors* singleVarEdgeResult = m_singleVarEdgeResultColors();
    if ( !singleVarEdgeResult ) return;

    // The held child is not visited by the recursive initialization, but it converts old result names
    singleVarEdgeResult->initAfterRead();

    if ( singleVarEdgeResult->resultVariableUiName() != RiaResultNames::undefinedResultName() )
    {
        owner.m_selectedKeywords.v().push_back( singleVarEdgeResult->resultVariableUiName() );
    }
}
