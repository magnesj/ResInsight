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

#include "RimPolygonFilter.h"

#include "cafPdmChildArrayField.h"
#include "cafPdmObsoleteFields.h"

class RimPolylineTarget;

//==================================================================================================
/// Old polygon filters had the targets of the polygon in the filter. They are moved to the internal polygon.
//==================================================================================================
class RimPolygonFilter_obsolete : public caf::PdmObsoleteFields<RimPolygonFilter>
{
public:
    explicit RimPolygonFilter_obsolete( RimPolygonFilter& owner );

protected:
    void propagate( RimPolygonFilter& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildArrayField<RimPolylineTarget*> m_targets;
};
