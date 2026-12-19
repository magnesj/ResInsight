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

#include "RimObjectNotesCollection.h"

#include "RimObjectNote.h"
#include "RimProject.h"

#include "cafPdmField.h"
#include "cafPdmUiFieldHandle.h"
#include "cafPdmUiModelChangeDetector.h"
#include "cafPdmUiObjectHandle.h"
#include "cafPdmXmlFieldHandle.h"

CAF_PDM_SOURCE_INIT( RimObjectNotesCollection, "ObjectNotesCollection" );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
static caf::PdmFieldHandle* ownNotesField( caf::PdmObject* object )
{
    if ( !object || !object->uiCapability() ) return nullptr;

    return object->uiCapability()->notesField();
}

//--------------------------------------------------------------------------------------------------
/// The entry refers to its object by the path from the project. The object must be reachable from the project
/// through fields that are saved, otherwise the entry loses its target when the project is reloaded.
//--------------------------------------------------------------------------------------------------
static bool isPersistableInProject( caf::PdmObject* object )
{
    auto* project = RimProject::current();
    if ( !project || !object ) return false;

    caf::PdmObjectHandle* current = object;
    while ( current != project )
    {
        auto* parentField = current->parentField();
        if ( !parentField || !parentField->xmlCapability() || !parentField->xmlCapability()->isIOWritable() ) return false;

        current = parentField->ownerObject();
        if ( !current ) return false;
    }

    return true;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimObjectNotesCollection::RimObjectNotesCollection()
{
    CAF_PDM_InitObject( "Object Notes" );

    CAF_PDM_InitFieldNoDefault( &m_notes, "Notes", "Notes" );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimObjectNotesCollection* RimObjectNotesCollection::current()
{
    auto* project = RimProject::current();
    return project ? project->objectNotesCollection() : nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString RimObjectNotesCollection::notesFor( caf::PdmObject* object )
{
    if ( auto* field = ownNotesField( object ) )
    {
        return field->uiCapability() ? field->uiCapability()->uiValue().toString() : QString();
    }

    auto* collection = current();
    auto* note       = collection ? collection->noteFor( object ) : nullptr;
    return note ? note->notes() : QString();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimObjectNotesCollection::setNotesFor( caf::PdmObject* object, const QString& notes )
{
    if ( !object ) return false;

    if ( auto* field = ownNotesField( object ) )
    {
        auto* textField = dynamic_cast<caf::PdmField<QString>*>( field );
        if ( !textField ) return false;

        if ( textField->value() != notes ) caf::PdmUiModelChangeDetector::instance()->setModelChanged();
        textField->setValue( notes );
        object->updateAllRequiredEditors();
        return true;
    }

    auto* collection = current();
    if ( !collection || !canHoldNotes( object ) ) return false;

    if ( notes.isEmpty() )
    {
        collection->removeNoteFor( object );
    }
    else
    {
        auto* note = collection->noteFor( object );
        if ( !note ) note = collection->addNoteFor( object );
        if ( note->notes() != notes ) caf::PdmUiModelChangeDetector::instance()->setModelChanged();
        note->setNotes( notes );
    }

    object->updateAllRequiredEditors();
    return true;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimObjectNotesCollection::usesCollection( caf::PdmObject* object )
{
    return object && !ownNotesField( object ) && object != current() && !dynamic_cast<RimObjectNote*>( object ) &&
           !dynamic_cast<RimObjectNotesCollection*>( object );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool RimObjectNotesCollection::canHoldNotes( caf::PdmObject* object )
{
    return usesCollection( object ) && isPersistableInProject( object );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
caf::PdmObject* RimObjectNotesCollection::entryHolderFor( caf::PdmObject* object )
{
    auto* collection = current();
    return collection ? collection->noteFor( object ) : nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<RimObjectNote*> RimObjectNotesCollection::notes() const
{
    return m_notes.childrenByType();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimObjectNote* RimObjectNotesCollection::noteFor( const caf::PdmObject* object ) const
{
    if ( !object ) return nullptr;

    for ( const auto& note : m_notes )
    {
        if ( note && note->targetObject() == object ) return note.p();
    }

    return nullptr;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
RimObjectNote* RimObjectNotesCollection::addNoteFor( caf::PdmObject* object )
{
    if ( !usesCollection( object ) || object == this ) return nullptr;
    if ( auto* existing = noteFor( object ) ) return existing;

    auto* note = new RimObjectNote;
    note->setTargetObject( object );
    m_notes.push_back( note );

    caf::PdmUiModelChangeDetector::instance()->setModelChanged();
    object->updateAllRequiredEditors();

    return note;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimObjectNotesCollection::removeNoteFor( const caf::PdmObject* object )
{
    if ( auto* note = noteFor( object ) )
    {
        m_notes.removeChild( note );
        delete note;

        caf::PdmUiModelChangeDetector::instance()->setModelChanged();
        if ( auto* target = const_cast<caf::PdmObject*>( object ) ) target->updateAllRequiredEditors();
    }
}

//--------------------------------------------------------------------------------------------------
/// Notes of deleted objects have no target
//--------------------------------------------------------------------------------------------------
void RimObjectNotesCollection::removeOrphanedNotes()
{
    std::vector<RimObjectNote*> survivors;
    std::vector<RimObjectNote*> orphans;
    for ( RimObjectNote* note : m_notes.childrenByType() )
    {
        ( note->targetObject() ? survivors : orphans ).push_back( note );
    }

    if ( orphans.empty() ) return;

    // Removing the orphans one by one rebuilds the array for each of them
    m_notes.clearWithoutDelete();
    for ( auto* note : survivors )
    {
        m_notes.push_back( note );
    }

    for ( auto* note : orphans )
    {
        delete note;
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void RimObjectNotesCollection::deleteAllNotes()
{
    m_notes.deleteChildren();
}
