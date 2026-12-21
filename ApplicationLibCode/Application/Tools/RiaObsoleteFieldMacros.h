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

#include "cafPdmObject.h"

/// Obsolete fields are kept only to read old project files. They are never written, and hidden in the UI.
/// The naming convention is a "_OBSOLETE" suffix on the member (m_name_OBSOLETE).
/// obsoleteIn is the main release ("YYYY.MM") where the field was made obsolete, as a string literal.
/// The field is removed when the project file compatibility period has passed, see docs/agents/deprecation.md
/// and scripts/check_deprecations.py.

#define CAF_PDM_InitObsoleteField( field, keyword, default, obsoleteIn )                                       \
    {                                                                                                          \
        static_assert( sizeof( "" obsoleteIn ) > 1, "obsoleteIn must be a non-empty version string literal" ); \
        CAF_PDM_InitField( field, keyword, default, "" );                                                      \
        ( field )->xmlCapability()->setIOWritable( false );                                                    \
        ( field )->uiCapability()->setUiHidden( true );                                                        \
    }

#define CAF_PDM_InitObsoleteFieldNoDefault( field, keyword, obsoleteIn )                                       \
    {                                                                                                          \
        static_assert( sizeof( "" obsoleteIn ) > 1, "obsoleteIn must be a non-empty version string literal" ); \
        CAF_PDM_InitFieldNoDefault( field, keyword, "" );                                                      \
        ( field )->xmlCapability()->setIOWritable( false );                                                    \
        ( field )->uiCapability()->setUiHidden( true );                                                        \
    }
