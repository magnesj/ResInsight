#include "gtest/gtest.h"

#include "Components/RimCheckComponent.h"
#include "Components/RimNameComponent.h"
#include "Components/RimNotesComponent.h"
#include "RimSummaryMultiPlot.h"
#include "RimSummaryPlot.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmFieldScriptingCapability.h"
#include "cafPdmObject.h"

#include <memory>

namespace
{
class NameCheckComponentTestObject : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    NameCheckComponentTestObject()
        : m_name( this )
        , m_check( this )
        , m_notes( this )
    {
        CAF_PDM_InitObject( "Name Check Component Test Object" );
    }

    RimNameComponent  m_name;
    RimCheckComponent m_check;
    RimNotesComponent m_notes;

protected:
    caf::PdmFieldHandle* notesField() override { return m_notes.field(); }
};

CAF_PDM_SOURCE_INIT( NameCheckComponentTestObject, "NameCheckComponentTestObject" );
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimNameCheckComponentTest, FieldsAreRegisteredOnOwner )
{
    NameCheckComponentTestObject obj;

    auto fields = obj.fields();
    ASSERT_EQ( 3u, fields.size() );
    EXPECT_EQ( obj.m_name.field(), fields[0] );
    EXPECT_EQ( obj.m_check.field(), fields[1] );
    EXPECT_EQ( obj.m_notes.field(), fields[2] );

    EXPECT_EQ( QString( "Name" ), obj.m_name.field()->keyword() );
    EXPECT_EQ( QString( "IsChecked" ), obj.m_check.field()->keyword() );
    EXPECT_EQ( QString( "Notes" ), obj.m_notes.field()->keyword() );
    EXPECT_EQ( &obj, obj.m_name.field()->ownerObject() );

    EXPECT_TRUE( obj.m_name.name().isEmpty() );
    EXPECT_TRUE( obj.m_check.isChecked() );
    EXPECT_TRUE( obj.m_notes.notes().isEmpty() );
    EXPECT_EQ( obj.m_notes.field(), obj.uiCapability()->notesField() );
    EXPECT_TRUE( obj.m_check.field()->uiCapability()->isUiHidden() );

    EXPECT_TRUE( obj.m_name.field()->capability<caf::PdmAbstractFieldScriptingCapability>() != nullptr );
    EXPECT_TRUE( obj.m_check.field()->capability<caf::PdmAbstractFieldScriptingCapability>() != nullptr );
    EXPECT_TRUE( obj.m_notes.field()->capability<caf::PdmAbstractFieldScriptingCapability>() != nullptr );
}

//--------------------------------------------------------------------------------------------------
/// The Python generator and the gRPC field access use the script field name and the owner class keyword
//--------------------------------------------------------------------------------------------------
TEST( RimNameCheckComponentTest, NotesFieldIsScriptable )
{
    NameCheckComponentTestObject obj;

    auto scriptability = obj.m_notes.field()->capability<caf::PdmAbstractFieldScriptingCapability>();
    ASSERT_TRUE( scriptability != nullptr );

    EXPECT_EQ( QString( "Notes" ), scriptability->scriptFieldName() );
    EXPECT_TRUE( scriptability->isIOWriteable() );
    EXPECT_EQ( QString( "NameCheckComponentTestObject" ), obj.m_notes.field()->ownerClass() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimNameCheckComponentTest, SummaryPlotNotes )
{
    RimSummaryPlot plot;

    auto notesField = dynamic_cast<caf::PdmField<QString>*>( plot.uiCapability()->notesField() );
    ASSERT_TRUE( notesField != nullptr );
    EXPECT_EQ( QString( "Notes" ), notesField->keyword() );
    EXPECT_EQ( RimSummaryPlot::classKeywordStatic(), notesField->ownerClass() );
    EXPECT_TRUE( notesField->uiCapability()->isUiHidden() );

    auto scriptability = notesField->capability<caf::PdmAbstractFieldScriptingCapability>();
    ASSERT_TRUE( scriptability != nullptr );
    EXPECT_EQ( QString( "Notes" ), scriptability->scriptFieldName() );

    *notesField = "Plot notes";

    std::unique_ptr<RimSummaryPlot> copy( plot.copyObject<RimSummaryPlot>() );
    ASSERT_TRUE( copy );

    auto copiedNotesField = dynamic_cast<caf::PdmField<QString>*>( copy->uiCapability()->notesField() );
    ASSERT_TRUE( copiedNotesField != nullptr );
    EXPECT_EQ( QString( "Plot notes" ), copiedNotesField->value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimNameCheckComponentTest, SummaryMultiPlotNotes )
{
    RimSummaryMultiPlot plot;

    auto notesField = dynamic_cast<caf::PdmField<QString>*>( plot.uiCapability()->notesField() );
    ASSERT_TRUE( notesField != nullptr );
    EXPECT_EQ( QString( "Notes" ), notesField->keyword() );
    EXPECT_EQ( RimSummaryMultiPlot::classKeywordStatic(), notesField->ownerClass() );
    EXPECT_TRUE( notesField->uiCapability()->isUiHidden() );
    EXPECT_TRUE( notesField->capability<caf::PdmAbstractFieldScriptingCapability>() != nullptr );

    *notesField = "Multi plot notes";

    std::unique_ptr<RimSummaryMultiPlot> copy( plot.copyObject<RimSummaryMultiPlot>() );
    ASSERT_TRUE( copy );

    auto copiedNotesField = dynamic_cast<caf::PdmField<QString>*>( copy->uiCapability()->notesField() );
    ASSERT_TRUE( copiedNotesField != nullptr );
    EXPECT_EQ( QString( "Multi plot notes" ), copiedNotesField->value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimNameCheckComponentTest, XmlRoundTrip )
{
    NameCheckComponentTestObject obj;
    obj.m_name.setName( "My Name" );
    obj.m_check.setCheckState( false );
    obj.m_notes.setNotes( "My Notes" );

    const QString xml = obj.writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<Name>My Name</Name>" ) );
    EXPECT_TRUE( xml.contains( "<IsChecked>" ) );
    EXPECT_TRUE( xml.contains( "<Notes>My Notes</Notes>" ) );

    std::unique_ptr<caf::PdmObjectHandle> objFromXml(
        caf::PdmXmlObjectHandle::readUnknownObjectFromXmlString( xml, caf::PdmDefaultObjectFactory::instance(), false ) );
    auto copy = dynamic_cast<NameCheckComponentTestObject*>( objFromXml.get() );
    ASSERT_TRUE( copy );

    EXPECT_EQ( QString( "My Name" ), copy->m_name.name() );
    EXPECT_FALSE( copy->m_check.isChecked() );
    EXPECT_EQ( QString( "My Notes" ), copy->m_notes.notes() );
}