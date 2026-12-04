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

#include "RimControlVariableTools.h"

#include "RimControlVariableProvider.h"

#include "Rim3dView.h"

#include "cafPdmObjectHandle.h"

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
const RimControlVariableProvider* RimControlVariableTools::providerFor( const caf::PdmObjectHandle* object )
{
    if ( !object ) return nullptr;

    if ( auto* view = dynamic_cast<const Rim3dView*>( object ) ) return view;

    return object->firstAncestorOfType<Rim3dView>();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<int> RimControlVariableTools::intValue( const RimControlVariableProvider* provider, const QString& name )
{
    if ( !provider ) return std::nullopt;

    auto variable = provider->controlVariable( name );
    if ( !variable ) return std::nullopt;

    return variable->value.toInt();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::optional<QString> RimControlVariableTools::stringValue( const RimControlVariableProvider* provider, const QString& name )
{
    if ( !provider ) return std::nullopt;

    auto variable = provider->controlVariable( name );
    if ( !variable ) return std::nullopt;

    return variable->value.toString();
}
