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

#include "RimFileWellPath_obsolete.h"

#include "RiaObsoleteFieldMacros.h"

#include "RimTools.h"

#include "cafUtils.h"

#include <QFileInfo>

RIA_PDM_RegisterObsoleteFields( RimFileWellPath, RimFileWellPath_obsolete, "unknown" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimFileWellPath_obsolete::RimFileWellPath_obsolete( RimFileWellPath& owner )
    : caf::PdmObsoleteFields<RimFileWellPath>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_filePathInCache, "WellPathFilePathInCache" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimFileWellPath_obsolete::propagate( RimFileWellPath& owner, const caf::PdmReadContext& context )
{
    QString cachedPath = m_filePathInCache().path();
    if ( cachedPath.isEmpty() ) return;

    QString newCacheFileName = RimTools::getCacheRootDirectoryPathFromProject() + "_wellpaths/" + QFileInfo( cachedPath ).fileName();

    if ( caf::Utils::fileExists( newCacheFileName ) )
    {
        owner.setFilepath( newCacheFileName );
    }
}
