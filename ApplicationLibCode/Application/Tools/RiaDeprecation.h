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

#pragma once

#include <QString>

#include <functional>
#include <optional>
#include <vector>

//==================================================================================================
//
// Deprecation registry and helpers for informing users about deprecated features.
//
// The registry is the file GrpcInterface/Python/rips/deprecations.toml, embedded as a Qt resource.
// Use warn() or warnInteractive() with the registry id where a deprecated feature is used, and tag the
// code that must be removed together with the feature by a comment "DEPRECATED(<id>)".
// See docs/agents/deprecation.md.
//
//==================================================================================================
class RiaDeprecation
{
public:
    struct Version
    {
        int major = 0;
        int minor = 0;

        static std::optional<Version> parse( const QString& text );
        QString                       toString() const;
        auto                          operator<=>( const Version& other ) const = default;
    };

    struct Entry
    {
        QString                id;
        QString                title;
        QString                replacement;
        Version                deprecatedIn;
        std::optional<Version> removeIn;
        int                    issue         = 0;
        bool                   notifyClients = true;

        QString message() const;
        bool    isPastRemoval( const Version& currentVersion ) const;
    };

    // Parse registry content. Returns an empty vector and sets errorMessage if the content is invalid.
    static std::vector<Entry> parseRegistry( const QString& tomlText, QString* errorMessage = nullptr );

    // The registry embedded in the application
    static const std::vector<Entry>& entries();
    static const Entry*              find( const QString& id );
    static Version                   currentVersion();

    // Log a warning the first time a deprecated feature is used in a session
    static void warn( const QString& id );

    // As warn(), and in addition notify the user through a dialog (GUI only) once per session.
    // Use for features triggered interactively by the user.
    static void warnInteractive( const QString& id );

    // The GUI application installs a function that shows a message to the user
    static void setInteractiveNotifier( std::function<void( const QString& title, const QString& message )> notifier );

    // Collect the messages of entries with notifyClients set that are reported by warn() between
    // beginCollect() and endCollect(). Used to return deprecation warnings to gRPC clients.
    static void                 beginCollect();
    static std::vector<QString> endCollect();

    // Ends the collection when going out of scope, also if the collecting code throws.
    class ScopedCollector
    {
    public:
        ScopedCollector() { beginCollect(); }
        ~ScopedCollector() { endCollect(); }
        ScopedCollector( const ScopedCollector& )            = delete;
        ScopedCollector& operator=( const ScopedCollector& ) = delete;

        std::vector<QString> take() { return endCollect(); }
    };

    static void resetSessionStateForTesting();
    static void setRegistryForTesting( std::vector<Entry> entries );

private:
    static void report( const QString& id, bool interactive );
};
