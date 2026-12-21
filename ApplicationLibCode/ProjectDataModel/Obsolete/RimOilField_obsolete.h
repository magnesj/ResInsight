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

#include "RimOilField.h"

#include "cafPdmChildField.h"
#include "cafPdmObsoleteFields.h"

class RimEclipseViewCollection;
class RimFractureTemplateCollection;

//==================================================================================================
/// The fracture templates used to be stored directly in the oil field, and are now stored in the completion
/// template collection. The Eclipse views were moved to the generic view collection in project files newer than
/// version 2026.09.0.
//==================================================================================================
class RimOilField_obsolete : public caf::PdmObsoleteFields<RimOilField>
{
public:
    explicit RimOilField_obsolete( RimOilField& owner );

protected:
    void restructure( RimOilField& owner ) override;

private:
    caf::PdmChildField<RimFractureTemplateCollection*> m_fractureTemplateCollection;
    caf::PdmChildField<RimEclipseViewCollection*>      m_eclipseViewCollection;
};
