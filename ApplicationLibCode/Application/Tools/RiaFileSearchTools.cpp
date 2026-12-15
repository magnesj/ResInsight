/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2025     Equinor ASA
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

#include "RiaFileSearchTools.h"

#include "RiaFilePathTools.h"

#include <QDir>
#include <QFileInfo>
#include <QThread>
#include <QThreadPool>
#include <QtConcurrent>

#include <algorithm>

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QStringList RiaFileSearchTools::findFilesInFolders( const QStringList&                           folders,
                                                    const QStringList&                           fileFilters,
                                                    const std::function<bool( const QString& )>& callback )
{
    QStringList allFiles;

    if ( !callback && folders.size() > 1 )
    {
        // Listing a folder is dominated by file system latency, especially on network drives. Use several threads to hide it.
        QThreadPool pool;
        pool.setMaxThreadCount( std::min( 16, std::max( 4, QThread::idealThreadCount() ) ) );

        const QList<QStringList> filesPerFolder = QtConcurrent::blockingMapped( &pool,
                                                                                folders,
                                                                                [&fileFilters]( const QString& folder )
                                                                                {
                                                                                    QDir        qdir( folder );
                                                                                    QStringList files =
                                                                                        qdir.entryList( fileFilters, QDir::Files );
                                                                                    for ( QString& file : files )
                                                                                    {
                                                                                        file = qdir.absoluteFilePath( file );
                                                                                    }
                                                                                    return files;
                                                                                } );

        for ( const QStringList& files : filesPerFolder )
        {
            allFiles.append( files );
        }
        return allFiles;
    }

    for ( const auto& folder : folders )
    {
        QDir        qdir( folder );
        QStringList files = qdir.entryList( fileFilters, QDir::Files );

        if ( callback && !callback( qdir.absolutePath() ) )
        {
            return allFiles;
        }

        for ( const auto& file : files )
        {
            QString absFilePath = qdir.absoluteFilePath( file );
            allFiles.append( absFilePath );
        }
    }
    return allFiles;
}

namespace
{
//--------------------------------------------------------------------------------------------------
/// A filter part without wildcards names a single folder. Check it directly instead of listing and matching all
/// entries in the parent folder, which is expensive for folders with many entries and on network drives.
//--------------------------------------------------------------------------------------------------
QFileInfoList findSubFolders( const QString& parentDir, const QString& filterPart )
{
    const bool isLiteralName = !filterPart.isEmpty() && !filterPart.startsWith( '.' ) && !filterPart.contains( '*' ) &&
                               !filterPart.contains( '?' ) && !filterPart.contains( '[' );
    if ( isLiteralName )
    {
        const QFileInfo folderInfo( QDir( parentDir ).absoluteFilePath( filterPart ) );
        return folderInfo.isDir() ? QFileInfoList{ folderInfo } : QFileInfoList{};
    }

    QDir qdir( parentDir, filterPart, QDir::NoSort, QDir::Dirs | QDir::NoDotAndDotDot );
    return qdir.entryInfoList();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void findMatchingFoldersRecursivelyImpl( const QString&                               currentDir,
                                         const QString&                               folderFilter,
                                         QStringList&                                 matchingFolders,
                                         const std::function<bool( const QString& )>& callback,
                                         QStringList&                                 canonicalAncestors,
                                         bool                                         parallelizeSubFolders = false )
{
    if ( callback && !callback( currentDir ) )
    {
        return;
    }

    QStringList pathFilterPartList;
    if ( folderFilter.isEmpty() )
    {
        pathFilterPartList.push_back( "*" );
    }
    else
    {
        pathFilterPartList = folderFilter.split( RiaFilePathTools::separator() );
    }

    const QFileInfoList subDirs = findSubFolders( currentDir, pathFilterPartList[0] );

    if ( pathFilterPartList.size() == 1 && pathFilterPartList[0] == "*" )
    {
        matchingFolders.push_back( currentDir );
    }

    struct SubFolderTask
    {
        QString     path;
        QString     filter;
        QStringList ancestors;
    };
    QList<SubFolderTask> parallelTasks;

    for ( const QFileInfo& subDirInfo : subDirs )
    {
        const QString fullPath = subDirInfo.absoluteFilePath();

        // Resolving the canonical path is expensive, especially on network drives. Only do it for links, as the
        // canonical path of a regular folder can be derived from the canonical path of its parent.
        QString canonicalPath;
        if ( subDirInfo.isSymLink() || subDirInfo.isJunction() || canonicalAncestors.isEmpty() || canonicalAncestors.last().isEmpty() )
        {
            canonicalPath = subDirInfo.canonicalFilePath();
        }
        else
        {
            canonicalPath = QDir::cleanPath( canonicalAncestors.last() + "/" + subDirInfo.fileName() );
        }

        // Skip symbolic links pointing to a folder already in the current search path
        if ( !canonicalPath.isEmpty() && canonicalAncestors.contains( canonicalPath ) ) continue;

        QString nextPathFilter;

        if ( pathFilterPartList.size() == 1 && pathFilterPartList[0] == "*" )
        {
            nextPathFilter = "*";
        }
        else
        {
            auto nextFilterList = pathFilterPartList;
            nextFilterList.removeFirst();
            nextPathFilter = nextFilterList.join( RiaFilePathTools::separator() );
        }

        canonicalAncestors.push_back( canonicalPath );
        if ( parallelizeSubFolders )
        {
            parallelTasks.push_back( { fullPath, nextPathFilter, canonicalAncestors } );
        }
        else
        {
            findMatchingFoldersRecursivelyImpl( fullPath, nextPathFilter, matchingFolders, callback, canonicalAncestors );
        }
        canonicalAncestors.pop_back();
    }

    if ( !parallelTasks.isEmpty() )
    {
        // Search each sub folder, for example each realization, in its own thread to hide file system latency
        QThreadPool pool;
        pool.setMaxThreadCount( std::min( 16, std::max( 4, QThread::idealThreadCount() ) ) );

        const QList<QStringList> foldersPerTask =
            QtConcurrent::blockingMapped( &pool,
                                          parallelTasks,
                                          [&callback]( SubFolderTask task )
                                          {
                                              QStringList folders;
                                              findMatchingFoldersRecursivelyImpl( task.path, task.filter, folders, callback, task.ancestors );
                                              return folders;
                                          } );

        for ( const QStringList& folders : foldersPerTask )
        {
            matchingFolders.append( folders );
        }
    }
}

} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaFileSearchTools::findMatchingFoldersRecursively( const QString&                               currentDir,
                                                         const QString&                               folderFilter,
                                                         QStringList&                                 matchingFolders,
                                                         const std::function<bool( const QString& )>& callback )
{
    QStringList canonicalAncestors;
    canonicalAncestors.push_back( QFileInfo( currentDir ).canonicalFilePath() );
    // Searching in parallel is not possible when a callback is used, as it updates the user interface and can cancel the search
    findMatchingFoldersRecursivelyImpl( currentDir, folderFilter, matchingFolders, callback, canonicalAncestors, !callback );
}
