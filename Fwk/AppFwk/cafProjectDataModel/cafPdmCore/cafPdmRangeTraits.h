//##################################################################################################
//
//   Custom Visualization Core library
//   Copyright (C) 2011-2013 Ceetron AS
//
//   This library may be used under the terms of either the GNU General Public License or
//   the GNU Lesser General Public License as follows:
//
//   GNU General Public License Usage
//   This library is free software: you can redistribute it and/or modify
//   it under the terms of the GNU General Public License as published by
//   the Free Software Foundation, either version 3 of the License, or
//   (at your option) any later version.
//
//   This library is distributed in the hope that it will be useful, but WITHOUT ANY
//   WARRANTY; without even the implied warranty of MERCHANTABILITY or
//   FITNESS FOR A PARTICULAR PURPOSE.
//
//   See the GNU General Public License at <<http://www.gnu.org/licenses/gpl.html>>
//   for more details.
//
//   GNU Lesser General Public License Usage
//   This library is free software; you can redistribute it and/or modify
//   it under the terms of the GNU Lesser General Public License as published by
//   the Free Software Foundation; either version 2.1 of the License, or
//   (at your option) any later version.
//
//   This library is distributed in the hope that it will be useful, but WITHOUT ANY
//   WARRANTY; without even the implied warranty of MERCHANTABILITY or
//   FITNESS FOR A PARTICULAR PURPOSE.
//
//   See the GNU Lesser General Public License at <<http://www.gnu.org/licenses/lgpl-2.1.html>>
//   for more details.
//
//##################################################################################################
#pragma once

#include <type_traits>
#include <utility>

// MSVC accepts the standard attribute, but ignores it
#ifdef _MSC_VER
#define CAF_NO_UNIQUE_ADDRESS [[msvc::no_unique_address]]
#else
#define CAF_NO_UNIQUE_ADDRESS [[no_unique_address]]
#endif

// This is a separate header because cafPdmDataValueField.h is included twice, see cafPdmField.h

namespace caf
{
// Type of the range limits. Defined for numbers, and for std::pair<bool, number> where the range applies to the number.
template <typename T>
inline constexpr bool isPdmRangeNumber = std::is_arithmetic_v<T> && !std::is_same_v<T, bool>;

template <typename T>
struct PdmRangeTraits
{
    static constexpr bool isSupported = isPdmRangeNumber<T>;
    using LimitType                   = T;
    static T&       number( T& value ) { return value; }
    static const T& number( const T& value ) { return value; }
};
template <typename T>
struct PdmRangeTraits<std::pair<bool, T>>
{
    static constexpr bool isSupported = isPdmRangeNumber<T>;
    using LimitType                   = T;
    static T&       number( std::pair<bool, T>& value ) { return value.second; }
    static const T& number( const std::pair<bool, T>& value ) { return value.second; }
};

} // End of namespace caf
