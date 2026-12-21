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

#include "RimWellPath_obsolete.h"

#include "RiaLogging.h"
#include "RiaObsoleteFieldMacros.h"

#include "RimObsoleteTools.h"
#include "RimOilField.h"
#include "RimProject.h"

#include "Formations/RimWellFormationsCollection.h"
#include "Formations/RimWellFormationsFile.h"

RIA_PDM_RegisterObsoleteFields( RimWellPath, RimWellPath_obsolete, "2026.09" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimWellPath_obsolete::RimWellPath_obsolete( RimWellPath& owner )
    : caf::PdmObsoleteFields<RimWellPath>( owner )
{
    CAF_PDM_InitObsoleteFieldNoDefault( owner, &m_wellPathFormationFilePath, "WellPathFormationFilePath" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimWellPath_obsolete::propagate( RimWellPath& owner, const caf::PdmReadContext& context )
{
    // Migrate an old direct file path reference into the project-level well formations collection.
    if ( !RimObsoleteTools::isFileVersionEqualOrOlderThan( context, "2026.09.2" ) ) return;
    if ( owner.wellFormationsFile() || m_wellPathFormationFilePath().path().isEmpty() ) return;

    if ( auto oilField = RimProject::current()->activeOilField() )
    {
        if ( !oilField->wellFormationsCollection() ) oilField->wellFormationsCollection = new RimWellFormationsCollection();

        if ( auto file = oilField->wellFormationsCollection->findOrCreate( m_wellPathFormationFilePath().path() ) )
        {
            owner.setWellFormationsFile( *file, owner.formationKeyInFile() );
        }
        else
        {
            RiaLogging::error( file.error().toStdString() );
        }
    }
}
