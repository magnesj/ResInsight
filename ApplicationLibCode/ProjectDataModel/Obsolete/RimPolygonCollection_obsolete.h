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

#include "Polygons/RimPolygonCollection.h"

#include "cafPdmChildArrayField.h"
#include "cafPdmObsoleteFields.h"

class RimPolygonFile;

//==================================================================================================
/// Old projects had the polygon files in a separate field. The files are now stored polymorphically
/// in the sub collections, alongside the folders.
//==================================================================================================
class RimPolygonCollection_obsolete : public caf::PdmObsoleteFields<RimPolygonCollection>
{
public:
    explicit RimPolygonCollection_obsolete( RimPolygonCollection& owner );

protected:
    void restructure( RimPolygonCollection& owner ) override;

private:
    caf::PdmChildArrayField<RimPolygonFile*> m_polygonFiles;
};
