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

#include "RimProject.h"

#include "cafPdmChildArrayField.h"
#include "cafPdmObsoleteFields.h"

class RimEclipseCase;
class RimIdenticalGridCaseGroup;

//==================================================================================================
/// Old project files have the cases and case groups directly in the project. They are moved to the
/// analysis models of the oil field.
//==================================================================================================
class RimProject_obsolete : public caf::PdmObsoleteFields<RimProject>
{
public:
    explicit RimProject_obsolete( RimProject& owner );

protected:
    void restructure( RimProject& owner ) override;

private:
    caf::PdmChildArrayField<RimEclipseCase*>            m_cases;
    caf::PdmChildArrayField<RimIdenticalGridCaseGroup*> m_caseGroups;
};
