/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026- Equinor ASA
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

#include "RiaDeprecation.h"

#include "RiaLogging.h"
#include "RiaVersionInfo.h"

#include <QFile>
#include <QRegularExpression>

#include <tomlplusplus/toml.hpp>

#include <mutex>
#include <set>
#include <utility>

namespace
{
struct SessionState
{
    std::mutex                                                          mutex;
    std::set<QString>                                                   logged;
    std::set<QString>                                                   dialogShown;
    bool                                                                collecting = false;
    std::vector<QString>                                                collected;
    std::function<void( const QString& title, const QString& message )> notifier;
    std::optional<std::vector<RiaDeprecation::Entry>>                   registryOverride;
};

SessionState& sessionState()
{
    static SessionState state;
    return state;
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<RiaDeprecation::Version> RiaDeprecation::Version::parse( const QString& text )
{
    static const QRegularExpression regex( R"(^(\d{4})\.(\d{1,2})$)" );

    auto match = regex.match( text.trimmed() );
    if ( !match.hasMatch() ) return std::nullopt;

    return Version{ match.captured( 1 ).toInt(), match.captured( 2 ).toInt() };
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString RiaDeprecation::Version::toString() const
{
    return QString( "%1.%2" ).arg( major ).arg( minor, 2, 10, QChar( '0' ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString RiaDeprecation::Entry::message() const
{
    QString text = QString( "%1 is deprecated since %2" ).arg( title, deprecatedIn.toString() );

    if ( removeIn )
        text += QString( " and will be removed in %1." ).arg( removeIn->toString() );
    else
        text += ".";

    if ( !replacement.isEmpty() ) text += " " + replacement;

    return text;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RiaDeprecation::Entry::isPastRemoval( const Version& currentVersion ) const
{
    return removeIn && currentVersion >= *removeIn;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<RiaDeprecation::Entry> RiaDeprecation::parseRegistry( const QString& tomlText, QString* errorMessage )
{
    auto fail = [&]( const QString& message ) -> std::vector<Entry>
    {
        if ( errorMessage ) *errorMessage = message;
        return {};
    };

    toml::table table;
    try
    {
        table = toml::parse( tomlText.toStdString() );
    }
    catch ( const toml::parse_error& e )
    {
        return fail(
            QString( "Failed to parse deprecation registry: %1" ).arg( QString::fromUtf8( e.description().data(), (int)e.description().size() ) ) );
    }

    std::vector<Entry> result;

    const toml::node* itemsNode = table.get( "deprecation" );
    if ( !itemsNode ) return result;

    const toml::array* items = itemsNode->as_array();
    if ( !items ) return fail( "'deprecation' in the registry must be an array of tables, use [[deprecation]]" );

    for ( const auto& item : *items )
    {
        const toml::table* entryTable = item.as_table();
        if ( !entryTable ) return fail( "Deprecation registry entries must be tables" );

        auto readString = [&]( const char* key ) { return QString::fromStdString( ( *entryTable )[key].value_or( std::string() ) ); };

        Entry entry;
        entry.id          = readString( "id" );
        entry.title       = readString( "title" );
        entry.replacement = readString( "replacement" );
        entry.issue       = ( *entryTable )["issue"].value_or( 0 );

        if ( entryTable->contains( "notify_clients" ) )
        {
            auto notifyClients = ( *entryTable )["notify_clients"].value<bool>();
            if ( !notifyClients ) return fail( QString( "'notify_clients' must be a boolean for '%1'" ).arg( entry.id ) );
            entry.notifyClients = *notifyClients;
        }

        if ( entry.id.isEmpty() || entry.title.isEmpty() ) return fail( "Deprecation registry entries require 'id' and 'title'" );

        auto deprecatedIn = Version::parse( readString( "deprecated_in" ) );
        if ( !deprecatedIn ) return fail( QString( "Invalid or missing 'deprecated_in' for '%1'" ).arg( entry.id ) );
        entry.deprecatedIn = *deprecatedIn;

        if ( entryTable->contains( "remove_in" ) )
        {
            entry.removeIn = Version::parse( readString( "remove_in" ) );
            if ( !entry.removeIn ) return fail( QString( "Invalid 'remove_in' for '%1'" ).arg( entry.id ) );
        }

        if ( entry.notifyClients )
        {
            // The message is sent as gRPC metadata, which only allows printable ASCII
            for ( const QChar c : entry.message() )
            {
                if ( c.unicode() < 0x20 || c.unicode() > 0x7e )
                    return fail(
                        QString( "The message of '%1' must contain only printable ASCII characters because it is sent to gRPC clients" )
                            .arg( entry.id ) );
            }
        }

        result.push_back( entry );
    }

    return result;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const std::vector<RiaDeprecation::Entry>& RiaDeprecation::entries()
{
    if ( sessionState().registryOverride ) return *sessionState().registryOverride;

    static const std::vector<Entry> registry = []
    {
        QFile file( ":/deprecations/deprecations.toml" );
        if ( !file.open( QIODevice::ReadOnly | QIODevice::Text ) )
        {
            RiaLogging::error( "Failed to open the embedded deprecation registry." );
            return std::vector<Entry>();
        }

        QString errorMessage;
        auto    parsed = parseRegistry( QString::fromUtf8( file.readAll() ), &errorMessage );
        if ( !errorMessage.isEmpty() ) RiaLogging::error( errorMessage.toStdString() );

        return parsed;
    }();

    return registry;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const RiaDeprecation::Entry* RiaDeprecation::find( const QString& id )
{
    for ( const auto& entry : entries() )
    {
        if ( entry.id == id ) return &entry;
    }

    return nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RiaDeprecation::Version RiaDeprecation::currentVersion()
{
    return Version{ QString( RESINSIGHT_MAJOR_VERSION ).toInt(), QString( RESINSIGHT_MINOR_VERSION ).toInt() };
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::warn( const QString& id )
{
    report( id, false );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::warnInteractive( const QString& id )
{
    report( id, true );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::setInteractiveNotifier( std::function<void( const QString& title, const QString& message )> notifier )
{
    auto& state = sessionState();

    std::lock_guard<std::mutex> lock( state.mutex );
    state.notifier = std::move( notifier );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::beginCollect()
{
    auto& state = sessionState();

    std::lock_guard<std::mutex> lock( state.mutex );
    state.collecting = true;
    state.collected.clear();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<QString> RiaDeprecation::endCollect()
{
    auto& state = sessionState();

    std::lock_guard<std::mutex> lock( state.mutex );
    state.collecting = false;

    return std::exchange( state.collected, {} );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::resetSessionStateForTesting()
{
    auto& state = sessionState();

    std::lock_guard<std::mutex> lock( state.mutex );
    state.logged.clear();
    state.dialogShown.clear();
    state.collecting = false;
    state.collected.clear();
    state.notifier = nullptr;
    state.registryOverride.reset();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::setRegistryForTesting( std::vector<Entry> entries )
{
    auto& state = sessionState();

    std::lock_guard<std::mutex> lock( state.mutex );
    state.registryOverride = std::move( entries );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RiaDeprecation::report( const QString& id, bool interactive )
{
    const Entry* entry = find( id );
    if ( !entry )
    {
        RiaLogging::error( QString( "Unknown deprecation id '%1'." ).arg( id ).toStdString() );
        return;
    }

    const QString message = entry->message();

    bool                                                                logMessage = false;
    std::function<void( const QString& title, const QString& message )> notifier;
    {
        auto&                       state = sessionState();
        std::lock_guard<std::mutex> lock( state.mutex );

        logMessage = state.logged.insert( id ).second;

        if ( interactive && state.notifier && state.dialogShown.insert( id ).second ) notifier = state.notifier;

        if ( state.collecting && entry->notifyClients ) state.collected.push_back( message );
    }

    if ( logMessage ) RiaLogging::warning( "Deprecated: " + message.toStdString() );
    if ( notifier ) notifier( "Deprecated feature", message );
}
