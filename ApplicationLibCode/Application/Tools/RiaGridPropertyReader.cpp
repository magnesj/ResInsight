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

#include "RiaGridPropertyReader.h"

#include "RigCaseCellResultsData.h"
#include "RigEclipseCaseData.h"
#include "RigGridBase.h"
#include "RigResultAccessor.h"
#include "RigResultAccessorFactory.h"

#include <cmath>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<RiaGridPropertyReader> RiaGridPropertyReader::open( RigEclipseCaseData*            caseData,
                                                                  size_t                         gridIndex,
                                                                  RiaDefines::PorosityModelType  porosityModel,
                                                                  const RigEclipseResultAddress& address,
                                                                  std::optional<double>          infinityReplacement )
{
    if ( !caseData || gridIndex >= caseData->gridCount() ) return std::nullopt;

    auto resultsData = caseData->results( porosityModel );
    if ( !resultsData || !caseData->activeCellInfo( porosityModel ) ) return std::nullopt;
    if ( !resultsData->ensureKnownResultLoaded( address ) ) return std::nullopt;

    return RiaGridPropertyReader( caseData, gridIndex, porosityModel, address, infinityReplacement );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RiaGridPropertyReader::RiaGridPropertyReader( RigEclipseCaseData*            caseData,
                                              size_t                         gridIndex,
                                              RiaDefines::PorosityModelType  porosityModel,
                                              const RigEclipseResultAddress& address,
                                              std::optional<double>          infinityReplacement )
    : m_caseData( caseData )
    , m_gridIndex( gridIndex )
    , m_porosityModel( porosityModel )
    , m_address( address )
    , m_infinityReplacement( infinityReplacement )
    , m_frameIndex( 0 )
    , m_nextCell( 0 )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
size_t RiaGridPropertyReader::frameCount() const
{
    return m_caseData->results( m_porosityModel )->timeStepCount( m_address );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
size_t RiaGridPropertyReader::valueCount() const
{
    return m_caseData->grid( m_gridIndex )->cellCount();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RiaGridPropertyReader::beginFrame( size_t frameIndex )
{
    if ( frameIndex >= frameCount() ) return false;

    m_frameIndex = frameIndex;
    m_nextCell   = 0;

    return true;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
size_t RiaGridPropertyReader::read( double* dest, size_t maxCount )
{
    const size_t cellCount = valueCount();
    if ( m_nextCell >= cellCount || m_frameIndex >= frameCount() ) return 0;

    cvf::ref<RigResultAccessor> accessor =
        RigResultAccessorFactory::createFromResultAddress( m_caseData, m_gridIndex, m_porosityModel, m_frameIndex, m_address );
    if ( accessor.isNull() ) return 0;

    size_t count = 0;
    while ( count < maxCount && m_nextCell < cellCount )
    {
        double value = accessor->cellScalar( m_nextCell++ );
        if ( m_infinityReplacement && value == HUGE_VAL ) value = *m_infinityReplacement;

        dest[count++] = value;
    }

    return count;
}
