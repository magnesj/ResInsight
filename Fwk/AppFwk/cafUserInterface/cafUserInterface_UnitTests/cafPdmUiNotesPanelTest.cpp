#include "gtest/gtest.h"

#include "cafPdmField.h"
#include "cafPdmObject.h"
#include "cafPdmUiFieldHandle.h"
#include "cafPdmUiNotesPanel.h"

#include <QPlainTextEdit>

using namespace caf;

namespace
{
class NotesPanelTestObj : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    NotesPanelTestObj() { CAF_PDM_InitObject( "NotesPanelTestObj" ); }
};
CAF_PDM_SOURCE_INIT( NotesPanelTestObj, "NotesPanelTestObj" );
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( PdmUiNotesPanelTest, RendersMarkdownAndFollowsExternalChanges )
{
    PdmUiNotesPanel panel;
    EXPECT_EQ( nullptr, panel.currentObject() );

    NotesPanelTestObj obj;
    obj.setNotes( "# Heading\n\nSome **bold** text" );
    panel.showNotesFor( &obj );

    EXPECT_EQ( &obj, panel.currentObject() );
    EXPECT_TRUE( panel.renderedHtml().contains( "Heading" ) );
    EXPECT_TRUE( panel.renderedHtml().contains( "font-weight" ) );
    EXPECT_FALSE( panel.renderedHtml().contains( "**bold**" ) );

    // Changes from outside the panel (scripting, undo) are shown after the object notifies its editors
    obj.setNotes( "Changed text" );
    obj.uiCapability()->updateConnectedEditors();
    EXPECT_TRUE( panel.renderedHtml().contains( "Changed text" ) );
    EXPECT_FALSE( panel.renderedHtml().contains( "Heading" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( PdmUiNotesPanelTest, EditCommitsToObject )
{
    PdmUiNotesPanel   panel;
    NotesPanelTestObj obj;
    panel.showNotesFor( &obj );

    panel.setEditing( true );
    EXPECT_TRUE( panel.isEditing() );

    auto* edit = panel.findChild<QPlainTextEdit*>();
    ASSERT_TRUE( edit != nullptr );
    edit->setPlainText( "- one\n- two" );

    EXPECT_TRUE( obj.notes().isEmpty() );
    panel.setEditing( false );
    EXPECT_FALSE( panel.isEditing() );
    EXPECT_EQ( QString( "- one\n- two" ), obj.notes() );
    EXPECT_TRUE( panel.renderedHtml().contains( "two" ) );

    // Clearing the text removes the notes from the object
    panel.setEditing( true );
    edit->setPlainText( "" );
    panel.setEditing( false );
    EXPECT_TRUE( obj.notes().isEmpty() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( PdmUiNotesPanelTest, SelectionChangeCommitsEditsAndDeletedObjectClearsPanel )
{
    PdmUiNotesPanel   panel;
    NotesPanelTestObj first;
    NotesPanelTestObj second;
    second.setNotes( "second" );

    panel.showNotesFor( &first );
    panel.setEditing( true );
    panel.findChild<QPlainTextEdit*>()->setPlainText( "typed but not toggled" );

    panel.showNotesFor( &second );
    EXPECT_EQ( QString( "typed but not toggled" ), first.notes() );
    EXPECT_FALSE( panel.isEditing() );
    EXPECT_TRUE( panel.renderedHtml().contains( "second" ) );

    panel.showNotesFor( nullptr );
    EXPECT_EQ( nullptr, panel.currentObject() );

    {
        NotesPanelTestObj temporary;
        panel.showNotesFor( &temporary );
        EXPECT_EQ( &temporary, panel.currentObject() );
    }
    EXPECT_EQ( nullptr, panel.currentObject() );
}
