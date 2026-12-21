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

#include "RimEclipseStatisticsCase.h"

#include "cafPdmField.h"
#include "cafPdmObsoleteFields.h"

#include <QString>

//==================================================================================================
/// The well data source case used to be stored as the user description of the case. It is now stored as a pointer.
//==================================================================================================
class RimEclipseStatisticsCase_obsolete : public caf::PdmObsoleteFields<RimEclipseStatisticsCase>
{
public:
    explicit RimEclipseStatisticsCase_obsolete( RimEclipseStatisticsCase& owner );

protected:
    void propagate( RimEclipseStatisticsCase& owner, const caf::PdmReadContext& context ) override;

private:
    caf::PdmField<QString> m_wellDataSourceCase;
};
