/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026 Equinor ASA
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

#include "RigNNCData.h"

#include <QString>

#include <cstddef>
#include <vector>

class RigEclipseCaseData;

//--------------------------------------------------------------------------------------------------
/// One end of a non-neighbor connection. The ijk values are 0-based, and are 0 if the cell has no valid ijk.
//--------------------------------------------------------------------------------------------------
struct RiaNNCCell
{
    size_t gridIndex;
    size_t i;
    size_t j;
    size_t k;
};

struct RiaNNCConnection
{
    RiaNNCCell cell1;
    RiaNNCCell cell2;
};

struct RiaNNCProperty
{
    QString                   name;
    RigNNCData::NNCResultType type;
};

//--------------------------------------------------------------------------------------------------
/// Non-neighbor connection data as exposed to scripting interfaces. Shared by the Octave socket interface
/// and the gRPC interface. All functions require that the case data has a main grid.
//--------------------------------------------------------------------------------------------------
class RiaNNCTools
{
public:
    static bool hasConnectionData( const RigEclipseCaseData* caseData );

    static size_t           connectionCount( RigEclipseCaseData& caseData );
    static RiaNNCConnection connection( RigEclipseCaseData& caseData, size_t connectionIndex );

    // Dynamic, static and generated properties, in that order
    static std::vector<RiaNNCProperty> properties( RigEclipseCaseData& caseData );

    // All time steps of a dynamic property, or null if the property does not exist
    static const std::vector<std::vector<double>>* dynamicValues( RigEclipseCaseData& caseData, const QString& propertyName );

    // Values for one time step. The time step is ignored for static properties. Null if the property or time step does not exist.
    static const std::vector<double>*
        values( RigEclipseCaseData& caseData, RigNNCData::NNCResultType type, const QString& propertyName, size_t timeStep );
};
