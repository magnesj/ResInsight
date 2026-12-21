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

#include "cafPdmFieldScriptingCapability.h"
#include "cafPdmObject.h"
#include "cafPdmObsoleteFields.h"

/// Obsolete fields are kept only to read old project files. They are never written, and hidden in the UI.
///
/// Regular obsolete fields live in a holder class derived from caf::PdmObsoleteFields<Owner>, in
/// ProjectDataModel/Obsolete, and are registered with RIA_PDM_RegisterObsoleteFields. See docs/agents/deprecation.md.
/// obsoleteIn is the main release ("YYYY.MM") where the field was made obsolete, as a string literal.
///
/// The RIA_PDM_InitObsolete* macros below are only for obsolete fields that must stay in the class, because
/// existing scripts set them. There is one obsolete variant of each scriptable CAF_PDM_InitField macro. The field
/// is removed when the compatibility period has passed. The naming convention is a "_OBSOLETE" suffix on the member.

#define RIA_PDM_RegisterObsoleteFields( Owner, Holder, obsoleteIn )                                        \
    static_assert( sizeof( "" obsoleteIn ) > 1, "obsoleteIn must be a non-empty version string literal" ); \
    CAF_PDM_REGISTER_OBSOLETE_FIELDS( Owner, Holder, obsoleteIn )

#define RIA_PDM_MarkFieldObsolete( field, obsoleteIn )                                                     \
    static_assert( sizeof( "" obsoleteIn ) > 1, "obsoleteIn must be a non-empty version string literal" ); \
    ( field )->xmlCapability()->setIOWritable( false );                                                    \
    ( field )->uiCapability()->setUiHidden( true );

#define RIA_PDM_InitObsoleteField( field, keyword, default, obsoleteIn ) \
    {                                                                    \
        CAF_PDM_InitField( field, keyword, default, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                  \
    }

#define RIA_PDM_InitObsoleteFieldNoDefault( field, keyword, obsoleteIn ) \
    {                                                                    \
        CAF_PDM_InitFieldNoDefault( field, keyword, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                  \
    }

#define RIA_PDM_InitObsoleteScriptableField( field, keyword, default, obsoleteIn ) \
    {                                                                              \
        CAF_PDM_InitScriptableField( field, keyword, default, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                            \
    }

#define RIA_PDM_InitObsoleteScriptableFieldNoDefault( field, keyword, obsoleteIn ) \
    {                                                                              \
        CAF_PDM_InitScriptableFieldNoDefault( field, keyword, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                            \
    }

#define RIA_PDM_InitObsoleteScriptableFieldWithScriptKeyword( field, keyword, scriptKeyword, default, obsoleteIn ) \
    {                                                                                                              \
        CAF_PDM_InitScriptableFieldWithScriptKeyword( field, keyword, scriptKeyword, default, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                                                            \
    }

#define RIA_PDM_InitObsoleteScriptableFieldWithScriptKeywordNoDefault( field, keyword, scriptKeyword, obsoleteIn ) \
    {                                                                                                              \
        CAF_PDM_InitScriptableFieldWithScriptKeywordNoDefault( field, keyword, scriptKeyword, "" );                \
        RIA_PDM_MarkFieldObsolete( field, obsoleteIn );                                                            \
    }
