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

#include "RimFileWellPath.h"

#include "cafFilePath.h"
#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

//==================================================================================================
/// Legacy SSIHUB cache path used to migrate well paths saved before commit
/// bdb46d9df407878f0016ea2c150f44cc07fef698 removed the cache mechanism.
//==================================================================================================
class RimFileWellPath_obsolete : public caf::PdmObsoleteFields<RimFileWellPath>
{
public:
    explicit RimFileWellPath_obsolete( RimFileWellPath& owner );

protected:
    void propagate( RimFileWellPath& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<caf::FilePath> m_filePathInCache;
};
