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

#include "cafPdmObjectHandle.h"
#include "cafPdmObsoleteStorage.h"

#include <QString>

namespace RimObsoleteTools
{
// True if the file the object was read from has a version equal to or older than the version. The version of the
// file is given by the read context. If the root of the object tree is not a project (a copy or a template), the
// version of the current project is used. A file with an unknown version is considered to be current.
bool isFileVersionEqualOrOlderThan( const caf::PdmReadContext& context, const QString& version );

// Same as above for restructure(), where there is no read context. The version of the project that contains the object is
// used. If the object is not in a project, the version of the current project is used.
bool isFileVersionEqualOrOlderThan( const caf::PdmObjectHandle& owner, const QString& version );
} // namespace RimObsoleteTools
