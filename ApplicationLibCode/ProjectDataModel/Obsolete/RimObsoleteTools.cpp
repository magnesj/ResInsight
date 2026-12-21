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

#include "RimObsoleteTools.h"

#include "RiaApplication.h"
#include "RiaProjectFileTools.h"

#include "RimProject.h"

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimObsoleteTools::isFileVersionEqualOrOlderThan( const caf::PdmReadContext& context, const QString& version )
{
    QString fileVersion = context.fileVersion;

    if ( fileVersion.isEmpty() )
    {
        auto* project = RiaApplication::instance() ? RiaApplication::instance()->project() : nullptr;
        if ( !project ) return false;

        fileVersion = project->projectFileVersionString();
    }

    // An empty or non-numeric version is unknown, and is considered to be current
    if ( fileVersion.isEmpty() || !fileVersion.at( 0 ).isDigit() ) return false;

    return !RiaProjectFileTools::isCandidateVersionNewerThanOther( fileVersion, version );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimObsoleteTools::isFileVersionEqualOrOlderThan( const caf::PdmObjectHandle& owner, const QString& version )
{
    caf::PdmReadContext context;

    if ( auto* project = owner.firstAncestorOrThisOfType<RimProject>() )
    {
        context.fileVersion = project->projectFileVersionString();
    }

    return isFileVersionEqualOrOlderThan( context, version );
}
