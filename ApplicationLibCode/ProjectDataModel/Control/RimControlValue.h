/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026     Equinor ASA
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

#include <optional>
#include <variant>

//==================================================================================================
///
/// Typed value of a control variable. Holds an int, double, QString or bool.
///
//==================================================================================================
class RimControlValue
{
public:
    RimControlValue() = default;
    explicit RimControlValue( int value );
    explicit RimControlValue( double value );
    explicit RimControlValue( const QString& value );
    explicit RimControlValue( bool value );

    // Typed access. Returns nullopt if the value holds another type. No implicit conversions.
    std::optional<int>     toInt() const;
    std::optional<double>  toDouble() const;
    std::optional<QString> toString() const;
    std::optional<bool>    toBool() const;

    // Human-readable text for display, independent of type.
    QString displayText() const;

    bool operator==( const RimControlValue& other ) const;
    bool operator!=( const RimControlValue& other ) const;

private:
    std::variant<std::monostate, int, double, QString, bool> m_value;
};
