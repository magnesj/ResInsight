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

class RimControlVariableProvider;

namespace caf
{
class PdmObjectHandle;
}

namespace RimControlVariableTools
{
// Finds the provider for an in-view object through its Rim3dView ancestor (the object itself
// included). Returns nullptr if there is none.
const RimControlVariableProvider* providerFor( const caf::PdmObjectHandle* object );

// Typed convenience lookups. Return nullopt if the provider is null, the variable is missing or
// holds another type.
std::optional<int>     intValue( const RimControlVariableProvider* provider, const QString& name );
std::optional<QString> stringValue( const RimControlVariableProvider* provider, const QString& name );
} // namespace RimControlVariableTools
