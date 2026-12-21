/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026-     Equinor ASA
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

#include "RimEclipseView.h"

#include "cafPdmObsoleteFields.h"
#include "cafPdmPtrField.h"

class RimEclipseCase;

//==================================================================================================
/// The custom Eclipse case of the view is not used any more.
//==================================================================================================
class RimEclipseView_obsolete : public caf::PdmObsoleteFields<RimEclipseView>
{
public:
    explicit RimEclipseView_obsolete( RimEclipseView& owner );

private:
    caf::PdmPtrField<RimEclipseCase*> m_customEclipseCase;
};
