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

#pragma once

#include "ContourMap/RimStatisticsContourMap.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <QString>

#include <vector>

//==================================================================================================
/// The built-in formation filter was replaced by ensemble data filters (#14710). The old selection is no longer
/// applied, but a warning is logged when it is found in a project file.
//==================================================================================================
class RimStatisticsContourMap_obsolete : public caf::PdmObsoleteFields<RimStatisticsContourMap>
{
public:
    explicit RimStatisticsContourMap_obsolete( RimStatisticsContourMap& owner );

protected:
    void propagate( RimStatisticsContourMap& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<bool>                 m_enableFormationFilter;
    caf::PdmField<std::vector<QString>> m_selectedFormations;
};
