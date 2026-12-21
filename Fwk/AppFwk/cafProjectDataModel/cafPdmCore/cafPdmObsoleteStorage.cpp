#include "cafPdmObsoleteStorage.h"

#include "cafPdmFieldHandle.h"
#include "cafPdmLogging.h"
#include "cafPdmObjectHandle.h"

#include <atomic>

namespace caf
{
static std::atomic<int> s_liveHolderCount( 0 );

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmObsoleteFieldsBase::PdmObsoleteFieldsBase( PdmObjectHandle& owner )
    : m_owner( &owner )
{
    s_liveHolderCount++;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmObsoleteFieldsBase::~PdmObsoleteFieldsBase()
{
    s_liveHolderCount--;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
int PdmObsoleteFieldsBase::liveHolderCount()
{
    return s_liveHolderCount;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmObsoleteStorage::~PdmObsoleteStorage()
{
    if ( !holders.empty() && !isPropagated )
    {
        QString keywords;
        for ( auto* field : fields )
        {
            if ( presentFields.count( field ) > 0 ) keywords += field->keyword() + " ";
        }

        CAF_PDM_LOG_WARNING(
            QString( "Obsolete fields were deleted without being propagated. Keywords : %1" ).arg( keywords ) );
    }
}

} // namespace caf
