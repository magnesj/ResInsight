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

#include "RimWellPath.h"

#include "cafFilePath.h"
#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// The well formations file was referenced by a direct file path until 2026.09. It is now a reference
/// to a file in the well formations collection of the project.
//==================================================================================================
class RimWellPath_obsolete : public caf::PdmObsoleteFields<RimWellPath>
{
public:
    explicit RimWellPath_obsolete( RimWellPath& owner );

protected:
    void propagate( RimWellPath& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<caf::FilePath> m_wellPathFormationFilePath;
};
