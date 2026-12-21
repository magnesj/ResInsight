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

#include "RimStimPlanModelTemplateCollection.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The next id is no longer stored, the ids are found from the existing templates.
//==================================================================================================
class RimStimPlanModelTemplateCollection_obsolete : public caf::PdmObsoleteFields<RimStimPlanModelTemplateCollection>
{
public:
    explicit RimStimPlanModelTemplateCollection_obsolete( RimStimPlanModelTemplateCollection& owner );

private:
    caf::PdmField<int> m_nextValidId;
};
