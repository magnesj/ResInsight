//##################################################################################################
//
//   Custom Visualization Core library
//   Copyright (C) Ceetron Solutions AS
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

#include "gtest/gtest.h"

#include "cafMockObjects.h"

//--------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------
TEST( PdmScriptingTest, BasicUse )
{
    std::unique_ptr<MyPdmDocument> document( new MyPdmDocument );

    std::string fileExt = "py";

    std::unique_ptr<caf::PdmCodeGenerator> generator( caf::PdmCodeGeneratorFactory::instance()->create( fileExt ) );
    std::vector<QString>                   logMessages;
    auto generatedText = generator->generate( caf::PdmDefaultObjectFactory::instance(), logMessages );

    auto string = generatedText.toStdString();
}

//--------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------
TEST( PdmScriptingTest, CheckIsVector )
{
    InheritedDemoObj obj;

    auto isVector = obj.m_numbers.xmlCapability()->isVectorField();
    EXPECT_TRUE( isVector );

    // auto xmlCap = obj.xmlCapability();
    // auto string = xmlCap->writeObjectToXmlString();
}

namespace
{
int  uiArgumentCount = 0;
auto uiArgument( const QString& text )
{
    uiArgumentCount++;
    return text;
}
} // namespace

class UiArgumentsObj : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    UiArgumentsObj()
    {
        CAF_PDM_InitScriptableObject( "Object", "", "", uiArgument( "Object description" ) );
        CAF_PDM_InitScriptableField( &m_value, "MyValue", 0, "Value", "", uiArgument( "Tooltip" ), uiArgument( "Description" ) );
    }

    caf::PdmField<int> m_value;
};
CAF_PDM_SOURCE_INIT( UiArgumentsObj, "UiArgumentsObj" );

//--------------------------------------------------------------------------------------------------
/// The optional arguments are evaluated once, and not for each object
//--------------------------------------------------------------------------------------------------
TEST( PdmScriptingTest, OptionalMacroArguments )
{
    UiArgumentsObj first;
    UiArgumentsObj second;
    EXPECT_EQ( 3, uiArgumentCount );

    for ( auto* object : { &first, &second } )
    {
        EXPECT_EQ( QString( "Object description" ), object->uiCapability()->uiWhatsThis() );

        auto* fieldUi = object->m_value.uiCapability();
        EXPECT_EQ( caf::PdmAbstractFieldScriptingCapability::helpString( "Tooltip", "MyValue" ), fieldUi->uiToolTip() );
        EXPECT_EQ( QString( "Description" ), fieldUi->uiWhatsThis() );
    }

    EXPECT_EQ( QString( "Object description" ),
               caf::PdmObjectScriptingCapabilityRegister::scriptClassComment( "UiArgumentsObj" ) );
}
