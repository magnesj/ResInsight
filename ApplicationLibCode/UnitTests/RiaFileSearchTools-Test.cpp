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

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <algorithm>
#include <functional>
#include <iostream>
#include <limits>

namespace
{
//--------------------------------------------------------------------------------------------------
/// Creates a symbolic link to a folder. Returns false if a folder link is not supported, for example
/// on Windows where QFile::link creates a shortcut file
//--------------------------------------------------------------------------------------------------
bool createFolderLink( const QString& targetFolder, const QString& linkPath )
{
    if ( !QFile::link( targetFolder, linkPath ) ) return false;

    QFileInfo linkInfo( linkPath );
    return linkInfo.isSymLink() && linkInfo.isDir();
}

//--------------------------------------------------------------------------------------------------
/// Folder search as it was before canonical paths were derived from the parent folder. Resolves the
/// canonical path of every folder.
//--------------------------------------------------------------------------------------------------
void legacyFindMatchingFolders( const QString& currentDir, const QString& folderFilter, QStringList& matchingFolders, QStringList& canonicalAncestors )
{
    QStringList filterParts = folderFilter.isEmpty() ? QStringList( "*" ) : folderFilter.split( "/" );

    QDir        qdir( currentDir, filterParts[0], QDir::NoSort, QDir::Dirs | QDir::NoDotAndDotDot );
    QStringList subDirs = qdir.entryList();

    if ( filterParts.size() == 1 && filterParts[0] == "*" ) matchingFolders.push_back( currentDir );

    for ( const QString& subDir : subDirs )
    {
        QString       fullPath      = qdir.absoluteFilePath( subDir );
        const QString canonicalPath = QFileInfo( fullPath ).canonicalFilePath();
        if ( !canonicalPath.isEmpty() && canonicalAncestors.contains( canonicalPath ) ) continue;

        QString nextFilter = "*";
        if ( !( filterParts.size() == 1 && filterParts[0] == "*" ) )
        {
            QStringList nextParts = filterParts;
            nextParts.removeFirst();
            nextFilter = nextParts.join( "/" );
        }

        canonicalAncestors.push_back( canonicalPath );
        legacyFindMatchingFolders( fullPath, nextFilter, matchingFolders, canonicalAncestors );
        canonicalAncestors.pop_back();
    }
}

QStringList legacyFindFilesInFolders( const QStringList& folders, const QStringList& fileFilters )
{
    QStringList allFiles;
    for ( const auto& folder : folders )
    {
        QDir qdir( folder );
        for ( const auto& file : qdir.entryList( fileFilters, QDir::Files ) )
        {
            allFiles.append( qdir.absoluteFilePath( file ) );
        }
    }
    return allFiles;
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SymlinkToParentFolderIsNotSearchedRecursively )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/eclipse/model/loop -> root/eclipse
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "eclipse/model" ) );

    const QString eclipseFolder = rootDir.absoluteFilePath( "eclipse" );
    const QString modelFolder   = rootDir.absoluteFilePath( "eclipse/model" );
    if ( !createFolderLink( eclipseFolder, modelFolder + "/loop" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( eclipseFolder, "*", matchingFolders );

    EXPECT_EQ( 2, matchingFolders.size() );
    EXPECT_TRUE( matchingFolders.contains( eclipseFolder ) );
    EXPECT_TRUE( matchingFolders.contains( modelFolder ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SymlinkToFolderOutsideSearchPathIsFollowed )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/search/linked -> root/outside, and root/outside/sub
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "search" ) );
    ASSERT_TRUE( rootDir.mkpath( "outside/sub" ) );

    const QString searchFolder = rootDir.absoluteFilePath( "search" );
    if ( !createFolderLink( rootDir.absoluteFilePath( "outside" ), searchFolder + "/linked" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( searchFolder, "*", matchingFolders );

    EXPECT_EQ( 3, matchingFolders.size() );
    EXPECT_TRUE( matchingFolders.contains( searchFolder ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linked" ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linked/sub" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SiblingSymlinksToSameOutsideFolderAreBothFollowed )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/search/linkA -> root/outside, root/search/linkB -> root/outside, and root/outside/sub
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "search" ) );
    ASSERT_TRUE( rootDir.mkpath( "outside/sub" ) );

    const QString searchFolder  = rootDir.absoluteFilePath( "search" );
    const QString outsideFolder = rootDir.absoluteFilePath( "outside" );
    if ( !createFolderLink( outsideFolder, searchFolder + "/linkA" ) || !createFolderLink( outsideFolder, searchFolder + "/linkB" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( searchFolder, "*", matchingFolders );

    EXPECT_EQ( 5, matchingFolders.size() );
    EXPECT_TRUE( matchingFolders.contains( searchFolder ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linkA" ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linkA/sub" ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linkB" ) );
    EXPECT_TRUE( matchingFolders.contains( searchFolder + "/linkB/sub" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SymlinkToGrandparentFolderIsNotSearchedRecursively )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/eclipse/model/include/loop -> root/eclipse
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "eclipse/model/include" ) );

    const QString eclipseFolder = rootDir.absoluteFilePath( "eclipse" );
    const QString modelFolder   = rootDir.absoluteFilePath( "eclipse/model" );
    const QString includeFolder = rootDir.absoluteFilePath( "eclipse/model/include" );
    if ( !createFolderLink( eclipseFolder, includeFolder + "/loop" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( eclipseFolder, "*", matchingFolders );

    EXPECT_EQ( 3, matchingFolders.size() );
    EXPECT_TRUE( matchingFolders.contains( eclipseFolder ) );
    EXPECT_TRUE( matchingFolders.contains( modelFolder ) );
    EXPECT_TRUE( matchingFolders.contains( includeFolder ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SymlinksBetweenSiblingFoldersAreNotSearchedRecursively )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/search/a/toB -> root/search/b, root/search/b/toA -> root/search/a
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "search/a" ) );
    ASSERT_TRUE( rootDir.mkpath( "search/b" ) );

    const QString searchFolder = rootDir.absoluteFilePath( "search" );
    const QString aFolder      = searchFolder + "/a";
    const QString bFolder      = searchFolder + "/b";
    if ( !createFolderLink( bFolder, aFolder + "/toB" ) || !createFolderLink( aFolder, bFolder + "/toA" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( searchFolder, "*", matchingFolders );

    // Each link is followed once, and the link back to a folder already on the search path is skipped
    EXPECT_EQ( 5, matchingFolders.size() );
    EXPECT_TRUE( matchingFolders.contains( searchFolder ) );
    EXPECT_TRUE( matchingFolders.contains( aFolder ) );
    EXPECT_TRUE( matchingFolders.contains( aFolder + "/toB" ) );
    EXPECT_TRUE( matchingFolders.contains( bFolder ) );
    EXPECT_TRUE( matchingFolders.contains( bFolder + "/toA" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, SymlinkToParentFolderWithPathFilter )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    // root/realization-0/eclipse/model/loop -> root/realization-0/eclipse
    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "realization-0/eclipse/model" ) );

    const QString eclipseFolder = rootDir.absoluteFilePath( "realization-0/eclipse" );
    const QString modelFolder   = rootDir.absoluteFilePath( "realization-0/eclipse/model" );
    if ( !createFolderLink( eclipseFolder, modelFolder + "/loop" ) )
    {
        GTEST_SKIP() << "Symbolic links to folders are not supported";
    }

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( rootDir.absolutePath(), "realization-*/eclipse/model/*", matchingFolders );

    ASSERT_EQ( 1, matchingFolders.size() );
    EXPECT_EQ( modelFolder, matchingFolders.front() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, LiteralFilterPartsMatchOnlyExistingFolders )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    QDir rootDir( tempDir.path() );
    ASSERT_TRUE( rootDir.mkpath( "real-0/eclipse/model" ) );
    ASSERT_TRUE( rootDir.mkpath( "real-1/eclipse/other" ) );
    ASSERT_TRUE( rootDir.mkpath( "real-2/share" ) );
    QFile file( rootDir.absoluteFilePath( "real-2/eclipse" ) );
    ASSERT_TRUE( file.open( QIODevice::WriteOnly ) );
    file.close();

    QStringList matchingFolders;
    RiaFileSearchTools::findMatchingFoldersRecursively( tempDir.path(), "real-*/eclipse/model", matchingFolders );

    // real-1 has no model folder, and in real-2 'eclipse' is a file
    ASSERT_EQ( 1, matchingFolders.size() );
    EXPECT_EQ( rootDir.absoluteFilePath( "real-0/eclipse/model" ), matchingFolders.first() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, FindFilesInFoldersWithCallbackMatchesAndCanBeCancelled )
{
    QTemporaryDir tempDir;
    ASSERT_TRUE( tempDir.isValid() );

    QDir        rootDir( tempDir.path() );
    QStringList folders;
    for ( int i = 0; i < 100; i++ )
    {
        const QString name = QString( "real-%1" ).arg( i, 3, 10, QChar( '0' ) );
        ASSERT_TRUE( rootDir.mkpath( name ) );
        QFile file( rootDir.absoluteFilePath( name + "/CASE.SMSPEC" ) );
        ASSERT_TRUE( file.open( QIODevice::WriteOnly ) );
        folders.push_back( rootDir.absoluteFilePath( name ) );
    }

    const QStringList expected = RiaFileSearchTools::findFilesInFolders( folders, { "*.SMSPEC" } );
    ASSERT_EQ( 100, expected.size() );

    int         callbackCount = 0;
    QStringList withCallback  = RiaFileSearchTools::findFilesInFolders( folders,
                                                                        { "*.SMSPEC" },
                                                                       [&callbackCount]( const QString& )
                                                                       {
                                                                           callbackCount++;
                                                                           return true;
                                                                       } );
    EXPECT_EQ( expected, withCallback );
    EXPECT_EQ( 100, callbackCount );

    callbackCount        = 0;
    QStringList canceled = RiaFileSearchTools::findFilesInFolders( folders,
                                                                   { "*.SMSPEC" },
                                                                   [&callbackCount]( const QString& )
                                                                   {
                                                                       callbackCount++;
                                                                       return callbackCount < 10;
                                                                   } );
    EXPECT_EQ( 10, callbackCount );
    EXPECT_EQ( 9, canceled.size() );
}

//--------------------------------------------------------------------------------------------------
/// Benchmark on a real ensemble. Set RESINSIGHT_FOLDER_SEARCH_BENCHMARK_DIR to the root folder of an
/// ensemble, for example drogon-run. Timings are printed, and the result is compared with the legacy search
//--------------------------------------------------------------------------------------------------
TEST( RiaFileSearchTools, DISABLED_BenchmarkFolderSearchOnEnsemble )
{
    const QString rootFolder = qEnvironmentVariable( "RESINSIGHT_FOLDER_SEARCH_BENCHMARK_DIR", "/home/builder/fmu/drogon-run" );
    if ( !QDir( rootFolder ).exists() ) GTEST_SKIP() << "Ensemble folder not found: " << rootFolder.toStdString();

    const QStringList filters = { "*", "realization-*/iter-*", "realization-*/iter-*/eclipse/model", "realization-0/iter-0/eclipse/model" };
    const QStringList extensions = { "*.EGRID", "*.SMSPEC", "*.ESMRY" };

    // Report the fastest of several runs to reduce the influence of file system caching and other load
    const int runCount = 5;
    auto      fastest  = []( const std::function<void()>& run, int count )
    {
        qint64 best = std::numeric_limits<qint64>::max();
        for ( int i = 0; i < count; i++ )
        {
            QElapsedTimer timer;
            timer.start();
            run();
            best = std::min( best, timer.elapsed() );
        }
        return best;
    };

    for ( const QString& filter : filters )
    {
        // dev: one folder search for grid files and one for summary files, canonical path resolved for every folder
        QStringList  legacyFolders;
        QStringList  legacyFiles;
        const qint64 legacyMs = fastest(
            [&]()
            {
                for ( int i = 0; i < 2; i++ )
                {
                    legacyFolders.clear();
                    QStringList ancestors = { QFileInfo( rootFolder ).canonicalFilePath() };
                    legacyFindMatchingFolders( rootFolder, filter, legacyFolders, ancestors );
                    legacyFiles = legacyFindFilesInFolders( legacyFolders, extensions );
                }
            },
            runCount );

        // Current: a single folder search and a single file listing for all file types
        QStringList  folders;
        QStringList  files;
        const qint64 newMs = fastest(
            [&]()
            {
                folders.clear();
                RiaFileSearchTools::findMatchingFoldersRecursively( rootFolder, filter, folders );
                files = RiaFileSearchTools::findFilesInFolders( folders, extensions );
            },
            runCount );

        legacyFolders.sort();
        folders.sort();
        // Searching with a progress callback, as in the generic recursive file search dialog
        const qint64 callbackMs = fastest(
            [&]()
            {
                QStringList callbackFolders;
                auto        callback = []( const QString& ) { return true; };
                RiaFileSearchTools::findMatchingFoldersRecursively( rootFolder, filter, callbackFolders, callback );
                RiaFileSearchTools::findFilesInFolders( callbackFolders, extensions, callback );
            },
            runCount );

        legacyFiles.sort();
        files.sort();
        EXPECT_EQ( legacyFiles, files ) << "Filter: " << filter.toStdString();
        EXPECT_EQ( legacyFolders, folders ) << "Filter: " << filter.toStdString();

        std::cout << "Filter '" << filter.toStdString() << "': " << folders.size() << " folders, dev " << legacyMs << " ms, new " << newMs
                  << " ms, new with callback " << callbackMs << " ms\n";
    }
}
