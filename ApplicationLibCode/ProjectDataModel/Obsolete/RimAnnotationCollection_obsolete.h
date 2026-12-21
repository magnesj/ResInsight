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

#include "RimAnnotationCollection.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

class RimAnnotationGroupCollection;

//==================================================================================================
/// Polyline annotations were replaced by polygons and polygon files in the polygon collection.
//==================================================================================================
class RimAnnotationCollection_obsolete : public caf::PdmObsoleteFields<RimAnnotationCollection>
{
public:
    explicit RimAnnotationCollection_obsolete( RimAnnotationCollection& owner );

protected:
    void propagate( RimAnnotationCollection& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildField<RimAnnotationGroupCollection*> m_userDefinedPolylineAnnotations;
    caf::PdmChildField<RimAnnotationGroupCollection*> m_polylineFromFileAnnotations;
};
