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

#include "RimControlValue.h"

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimControlValue::RimControlValue( int value )
    : m_value( value )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimControlValue::RimControlValue( double value )
    : m_value( value )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimControlValue::RimControlValue( const QString& value )
    : m_value( value )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimControlValue::RimControlValue( bool value )
    : m_value( value )
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<int> RimControlValue::toInt() const
{
    if ( auto* v = std::get_if<int>( &m_value ) ) return *v;
    return std::nullopt;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<double> RimControlValue::toDouble() const
{
    if ( auto* v = std::get_if<double>( &m_value ) ) return *v;
    return std::nullopt;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<QString> RimControlValue::toString() const
{
    if ( auto* v = std::get_if<QString>( &m_value ) ) return *v;
    return std::nullopt;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<bool> RimControlValue::toBool() const
{
    if ( auto* v = std::get_if<bool>( &m_value ) ) return *v;
    return std::nullopt;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString RimControlValue::displayText() const
{
    if ( auto* i = std::get_if<int>( &m_value ) ) return QString::number( *i );
    if ( auto* d = std::get_if<double>( &m_value ) ) return QString::number( *d );
    if ( auto* s = std::get_if<QString>( &m_value ) ) return *s;
    if ( auto* b = std::get_if<bool>( &m_value ) ) return *b ? "true" : "false";
    return {};
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimControlValue::operator==( const RimControlValue& other ) const
{
    return m_value == other.m_value;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimControlValue::operator!=( const RimControlValue& other ) const
{
    return !( *this == other );
}
