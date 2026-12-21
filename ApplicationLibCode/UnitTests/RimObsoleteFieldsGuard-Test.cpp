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

#include "gtest/gtest.h"

#include "RiaTestDataDirectory.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmObsoleteFields.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QRegularExpression>
#include <QStringList>
#include <QTextStream>

#include <set>

//--------------------------------------------------------------------------------------------------
/// Obsolete fields must live in holder classes in ProjectDataModel/Obsolete. Only the scriptable obsolete fields
/// that existing scripts still set are allowed to remain in the owner classes.
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsGuardTest, ObsoleteFieldsAreOnlyDeclaredInHolders )
{
    const std::set<QString> allowedScriptableFields = { "m_widthScaleFactor_OBSOLETE", "m_useAutoShortName_OBSOLETE" };

    const QString sourceRoot = QDir( QString( "%1/../.." ).arg( TEST_DATA_DIR ) ).canonicalPath();
    ASSERT_FALSE( sourceRoot.isEmpty() );

    const QRegularExpression obsoleteMember( "\\b(m_\\w+_(OBSOLETE|obsolete))\\b" );
    const QRegularExpression obsoleteInit( "\\b(RIA_PDM_InitObsolete\\w*)\\(\\s*&(\\w+)" );

    QStringList problems;

    QDirIterator it( sourceRoot, { "*.h", "*.cpp" }, QDir::Files, QDirIterator::Subdirectories );
    while ( it.hasNext() )
    {
        const QString path = it.next();
        if ( path.contains( "/Obsolete/" ) || path.contains( "/UnitTests/" ) || path.contains( "RiaObsoleteFieldMacros.h" ) ) continue;

        QFile file( path );
        if ( !file.open( QIODevice::ReadOnly | QIODevice::Text ) ) continue;

        QTextStream   stream( &file );
        const QString text = stream.readAll();

        auto memberMatches = obsoleteMember.globalMatch( text );
        while ( memberMatches.hasNext() )
        {
            const QString name = memberMatches.next().captured( 1 );
            if ( !allowedScriptableFields.count( name ) ) problems << QString( "%1: %2" ).arg( path, name );
        }

        auto initMatches = obsoleteInit.globalMatch( text );
        while ( initMatches.hasNext() )
        {
            const QString name = initMatches.next().captured( 2 );
            if ( !allowedScriptableFields.count( name ) ) problems << QString( "%1: %2" ).arg( path, name );
        }
    }

    EXPECT_TRUE( problems.isEmpty() ) << "Move these obsolete fields to a holder class in ProjectDataModel/Obsolete:\n"
                                      << problems.join( "\n" ).toStdString();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsGuardTest, RegisteredHoldersAreValid )
{
    auto* registry = caf::PdmObsoleteFieldRegistry::instance();
    EXPECT_FALSE( registry->entries().empty() );

    const auto problems = registry->validate( caf::PdmDefaultObjectFactory::instance() );

    QStringList messages;
    for ( const auto& problem : problems )
    {
        messages << problem;
    }
    EXPECT_TRUE( problems.empty() ) << messages.join( "\n" ).toStdString();
}