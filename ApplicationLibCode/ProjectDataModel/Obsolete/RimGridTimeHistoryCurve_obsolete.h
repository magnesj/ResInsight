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

#include "RimGridTimeHistoryCurve.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// Before 2025.03 the data source was a single geometry selection item, now there is one data source per
/// case type. When this class is removed, the inheritance of RimGeometrySelectionItem_OBSOLETE can be
/// removed as well.
//==================================================================================================
class RimGridTimeHistoryCurve_obsolete : public caf::PdmObsoleteFields<RimGridTimeHistoryCurve>
{
public:
    explicit RimGridTimeHistoryCurve_obsolete( RimGridTimeHistoryCurve& owner );

protected:
    void propagate( RimGridTimeHistoryCurve& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimGeometrySelectionItem_OBSOLETE*> m_geometrySelectionItem;
};
