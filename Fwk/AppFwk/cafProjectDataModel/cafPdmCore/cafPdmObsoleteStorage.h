#pragma once

#include <QString>

#include <map>
#include <memory>
#include <set>
#include <vector>

namespace caf
{
class PdmObjectHandle;
class PdmFieldHandle;

//==================================================================================================
/// Information about the file being read, available when obsolete fields are propagated
//==================================================================================================
struct PdmReadContext
{
    // Version of the file the object was read from. Empty if the version is not known, for instance when the
    // object is read from a string that is not part of a project file.
    QString fileVersion;
};

//==================================================================================================
/// Base class for the holders of obsolete fields. A holder contains the fields that exist only to read
/// old files, and the code that migrates the values into the current data model.
/// The holder is not a PdmObject. See PdmObsoleteFields<> in cafPdmObsoleteFields.h (cafPdmXml).
//==================================================================================================
class PdmObsoleteFieldsBase
{
public:
    explicit PdmObsoleteFieldsBase( PdmObjectHandle& owner );
    virtual ~PdmObsoleteFieldsBase();

    PdmObjectHandle* ownerObject() const { return m_owner; }

    // Moves child objects from obsolete fields into the live object tree. Called right after a top level read.
    virtual void restructureOwner() = 0;

    // Moves values from obsolete fields into the current model. Called before initAfterRead().
    virtual void propagateOwner( const PdmReadContext& context ) = 0;

    // Number of holders that are alive. Used to skip the migration passes when no obsolete keyword was read.
    static int liveHolderCount();

private:
    PdmObjectHandle* m_owner;
};

//==================================================================================================
/// The obsolete fields and holders of one object. Owned by the PdmObjectHandle, and only present for
/// objects that have read an obsolete keyword.
//==================================================================================================
class PdmObsoleteStorage
{
public:
    PdmObsoleteStorage() = default;
    ~PdmObsoleteStorage();
    PdmObsoleteStorage( const PdmObsoleteStorage& )            = delete;
    PdmObsoleteStorage& operator=( const PdmObsoleteStorage& ) = delete;

    // Holders ordered with the holder of the most basic class first
    std::vector<std::unique_ptr<PdmObsoleteFieldsBase>> holders;

    // The obsolete fields of all the holders. The fields are owned by the holders.
    std::vector<PdmFieldHandle*> fields;

    // The fields that had a keyword in the file
    std::set<const PdmFieldHandle*> presentFields;

    // True when the holders have been through the propagate pass
    bool isPropagated = false;
};

} // namespace caf
