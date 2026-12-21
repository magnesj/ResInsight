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

#include "RimEclipseCase.h"

#include "cafPdmChildArrayField.h"
#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

class RimEclipseContourMapViewCollection;
class RimEclipseView;
class RimWellTargetMapping;

//==================================================================================================
/// Old project files have the views, contour maps and well target mappings directly in the case. They are
/// moved to the view collection of the case, the contour map collection of the oil field, and the data analytics
/// collection of the case.
//==================================================================================================
class RimEclipseCase_obsolete : public caf::PdmObsoleteFields<RimEclipseCase>
{
public:
    explicit RimEclipseCase_obsolete( RimEclipseCase& owner );

protected:
    void restructure( RimEclipseCase& owner ) override;
    void propagate( RimEclipseCase& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmChildArrayField<RimEclipseView*>                m_reservoirViews;
    caf::PdmChildField<RimEclipseContourMapViewCollection*> m_contourMapCollection;
    caf::PdmChildArrayField<RimWellTargetMapping*>          m_wellTargetMappings;

    bool m_hasMovedContourMaps = false;
};
