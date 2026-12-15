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

#include "RiaFileSearchTools.h"
#include "RiaPerformanceTestTools.h"

#include <QDir>
#include <QFile>
#include <QString>
#include <QTemporaryDir>

#include <cstdlib>

namespace
{
size_t envSize( const char* name, size_t defaultValue )
{
    const char* value = std::getenv( name );
    if ( !value ) return defaultValue;
    long long parsed = std::atoll( value );
    return parsed > 0 ? static_cast<size_t>( parsed ) : defaultValue;
}

//--------------------------------------------------------------------------------------------------
/// Creates a folder structure similar to an FMU ensemble:
///   realization-N/iter-0/eclipse/model/CASE-N.{EGRID,SMSPEC,UNSMRY}
/// and some other folders in each realization
//--------------------------------------------------------------------------------------------------
bool createSyntheticEnsemble( const QString& rootFolder, size_t realizationCount )
{
    QDir rootDir( rootFolder );
    for ( size_t i = 0; i < realizationCount; i++ )
    {
        const QString realization = QString( "realization-%1/iter-0" ).arg( i );
        for ( const QString& subFolder : { "eclipse/model", "logs", "share/results", "fmuconfig/input" } )
        {
            if ( !rootDir.mkpath( realization + "/" + subFolder ) ) return false;
        }

        for ( const QString& extension : { "EGRID", "SMSPEC", "UNSMRY" } )
        {
            QFile file( rootDir.absoluteFilePath( QString( "%1/eclipse/model/CASE-%2.%3" ).arg( realization ).arg( i ).arg( extension ) ) );
            if ( !file.open( QIODevice::WriteOnly ) ) return false;
        }
    }
    return true;
}
} // namespace

//--------------------------------------------------------------------------------------------------
/// Times the folder and file search used when importing an ensemble.
///
/// Only uses the public RiaFileSearchTools API, so the same test file can be dropped into other builds to compare
/// results. The ensemble is created in a temporary folder. The number of realizations is controlled by the environment
/// variable RESINSIGHT_PERF_FILE_SEARCH_REALIZATIONS (default 10000).
///
/// To measure an existing ensemble, for example on a network drive, set RESINSIGHT_PERF_FILE_SEARCH_DIR to the root
/// folder of the ensemble. The counts of the found folders and files are not checked in that case.
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchToolsPerformance, DISABLED_Perf_EnsembleFolderAndFileSearch )
{
    using namespace RiaPerformanceTestTools;

    const size_t  realizationCount = envSize( "RESINSIGHT_PERF_FILE_SEARCH_REALIZATIONS", 10000 );
    const QString externalRoot     = qEnvironmentVariable( "RESINSIGHT_PERF_FILE_SEARCH_DIR" );

    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    const bool    useExternalRoot = !externalRoot.isEmpty();
    const QString rootFolder      = useExternalRoot ? externalRoot : tempDir.path();
    if ( !useExternalRoot ) ASSERT_TRUE( createSyntheticEnsemble( rootFolder, realizationCount ) );

    const QStringList fileFilters = { "*.EGRID", "*.SMSPEC", "*.ESMRY" };
    const QString     fixedFilter = "realization-*/iter-0/eclipse/model";
    const int         runCount    = 3;

    // Search all folders
    QStringList  allFolders;
    const double allFoldersSeconds = bestOfSeconds( runCount,
                                                    [&]()
                                                    {
                                                        allFolders.clear();
                                                        RiaFileSearchTools::findMatchingFoldersRecursively( rootFolder, "*", allFolders );
                                                    } );

    // Search folders with a filter where the last parts are fixed folder names
    QStringList  modelFolders;
    const double modelFoldersSeconds =
        bestOfSeconds( runCount,
                       [&]()
                       {
                           modelFolders.clear();
                           RiaFileSearchTools::findMatchingFoldersRecursively( rootFolder, fixedFilter, modelFolders );
                       } );

    // List files in the folders found
    QStringList  files;
    const double filesSeconds =
        bestOfSeconds( runCount, [&]() { files = RiaFileSearchTools::findFilesInFolders( modelFolders, fileFilters ); } );

    // Search with a callback, as in the recursive file search dialog
    QStringList  callbackFiles;
    const double callbackSeconds =
        bestOfSeconds( runCount,
                       [&]()
                       {
                           auto callback = []( const QString& ) { return true; };

                           QStringList folders;
                           RiaFileSearchTools::findMatchingFoldersRecursively( rootFolder, fixedFilter, folders, callback );
                           callbackFiles = RiaFileSearchTools::findFilesInFolders( folders, fileFilters, callback );
                       } );

    if ( !useExternalRoot )
    {
        // Each realization has 9 folders including the realization folder, and the root folder itself is included
        EXPECT_EQ( static_cast<int>( realizationCount * 9 + 1 ), allFolders.size() );
        EXPECT_EQ( static_cast<int>( realizationCount ), modelFolders.size() );
        EXPECT_EQ( static_cast<int>( realizationCount * 2 ), files.size() );
        EXPECT_EQ( files, callbackFiles );
    }

    recordSeconds( "folders_all", allFoldersSeconds );
    recordSeconds( "folders_fixed_names", modelFoldersSeconds );
    recordSeconds( "files", filesSeconds );
    recordSeconds( "search_with_callback", callbackSeconds );
}
