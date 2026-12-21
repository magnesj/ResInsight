/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2017     Statoil ASA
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

#include "RimWellPathCompletionSettings.h"

#include "cafPdmChildField.h"
#include "cafPdmField.h"
#include "cafPdmObject.h"

class RimFishbonesCollection;
class RimMswSegmentCollection;
class RimPerforationCollection;
class RimSegmentCollection;
class RimValveCollection;
class RimStimPlanModelCollection;
class RimWellPathComponentInterface;
class RimWellPathFracture;
class RimWellPathFractureCollection;
class RimWellPathValve;

//==================================================================================================
///
///
//==================================================================================================
class RimWellPathCompletions : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    RimWellPathCompletions();

    RimFishbonesCollection*        fishbonesCollection() const;
    RimPerforationCollection*      perforationCollection() const;
    RimValveCollection*            valveCollection() const;
    RimWellPathFractureCollection* fractureCollection() const;
    RimStimPlanModelCollection*    stimPlanModelCollection() const;
    RimMswSegmentCollection*       mswSegmentCollection() const;
    RimSegmentCollection*          segmentCollection() const;

    std::vector<RimWellPathComponentInterface*>       allCompletionsNoConst() const;
    std::vector<const RimWellPathComponentInterface*> allCompletions() const;
    bool                                              hasCompletions() const;
    void                                              setUnitSystemSpecificDefaults();

    std::vector<RimWellPathValve*>    valves() const;
    std::vector<RimWellPathFracture*> allFractures() const;
    std::vector<RimWellPathFracture*> activeFractures() const;

protected:
    void defineUiOrdering( QString uiConfigName, caf::PdmUiOrdering& uiOrdering ) override;
    void defineUiTreeOrdering( caf::PdmUiTreeOrdering& uiTreeOrdering, QString uiConfigName ) override;

private:
    caf::PdmChildField<RimFishbonesCollection*>        m_fishbonesCollection;
    caf::PdmChildField<RimPerforationCollection*>      m_perforationCollection;
    caf::PdmChildField<RimValveCollection*>            m_valveCollection;
    caf::PdmChildField<RimWellPathFractureCollection*> m_fractureCollection;
    caf::PdmChildField<RimStimPlanModelCollection*>    m_stimPlanModelCollection;
    caf::PdmChildField<RimMswSegmentCollection*>       m_mswSegmentCollection;
    caf::PdmChildField<RimSegmentCollection*>          m_segmentCollection;
};
