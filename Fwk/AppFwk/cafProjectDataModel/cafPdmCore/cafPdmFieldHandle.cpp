#include "cafPdmFieldHandle.h"

#include "cafAssert.h"
#include "cafPdmFieldCapability.h"

#include <algorithm>

namespace caf
{

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::setKeyword( const QString& keyword )
{
    m_keyword = keyword;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool PdmFieldHandle::hasChildren() const
{
    return !children().empty();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmFieldHandle::~PdmFieldHandle()
{
    size_t index         = 0;
    auto   deleteIfOwned = [this, &index]( PdmFieldCapability* capability )
    {
        const bool isOwned = !m_dynamicData || std::ranges::count( m_dynamicData->m_notOwnedIndices, index ) == 0;
        if ( isOwned ) delete capability;
        index++;
    };

    std::ranges::for_each( m_capabilities, deleteIfOwned );
    if ( m_dynamicData ) std::ranges::for_each( m_dynamicData->m_additionalCapabilities, deleteIfOwned );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
PdmFieldHandle::DynamicData& PdmFieldHandle::getOrCreateDynamicData()
{
    if ( !m_dynamicData ) m_dynamicData = std::make_unique<DynamicData>();

    return *m_dynamicData;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::addCapability( PdmFieldCapability* capability, bool takeOwnership )
{
    CAF_ASSERT( capability );

    if ( !takeOwnership ) getOrCreateDynamicData().m_notOwnedIndices.push_back( capabilities().size() );

    for ( PdmFieldCapability*& entry : m_capabilities )
    {
        if ( !entry )
        {
            entry = capability;
            return;
        }
    }

    getOrCreateDynamicData().m_additionalCapabilities.push_back( capability );
}

//--------------------------------------------------------------------------------------------------
/// This function is called to configure capabilities for the field handle. This can be used to avoid duplicated code
/// when setting options for *.uiCapability() and *.xmlCapability().
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::configureCapabilities()
{
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool PdmFieldHandle::matchesKeyword( const QString& keyword ) const
{
    if ( m_keyword == keyword ) return true;

    return matchesKeywordAlias( keyword );
}

//--------------------------------------------------------------------------------------------------
/// The class of the ownerObject() can be different to ownerClass().
/// This is because the ownerClass() may be a super-class to the instantiated owner object.
//--------------------------------------------------------------------------------------------------
caf::PdmObjectHandle* PdmFieldHandle::ownerObject()
{
    return m_ownerObject;
}

//--------------------------------------------------------------------------------------------------
/// Get the class in the class hierarchy the field actually belongs to.
/// This can be different to ownerObject's class, which may be a sub-class.
//--------------------------------------------------------------------------------------------------
QString PdmFieldHandle::ownerClass() const
{
    return m_ownerClass;
}

//--------------------------------------------------------------------------------------------------
/// Set the class in the class hierarchy the field actually belongs to.
/// This can be different to ownerObject's class, which may be a sub-class.
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::setOwnerClass( const QString& ownerClass )
{
    m_ownerClass = ownerClass;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool PdmFieldHandle::hasPtrReferencedObjects() const
{
    std::vector<PdmObjectHandle*> ptrReffedObjs = ptrReferencedObjects();
    return !ptrReffedObjs.empty();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<caf::PdmFieldCapability*> PdmFieldHandle::capabilities() const
{
    std::vector<caf::PdmFieldCapability*> allCapabilities;

    for ( PdmFieldCapability* capability : m_capabilities )
    {
        if ( capability ) allCapabilities.push_back( capability );
    }

    if ( m_dynamicData )
    {
        const auto& additional = m_dynamicData->m_additionalCapabilities;
        allCapabilities.insert( allCapabilities.end(), additional.begin(), additional.end() );
    }

    return allCapabilities;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::registerKeywordAlias( const QString& alias )
{
    getOrCreateDynamicData().m_keywordAliases.push_back( alias );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
bool PdmFieldHandle::matchesKeywordAlias( const QString& keyword ) const
{
    if ( !m_dynamicData ) return false;

    for ( const QString& alias : m_dynamicData->m_keywordAliases )
    {
        if ( alias == keyword ) return true;
    }
    return false;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
std::vector<QString> PdmFieldHandle::keywordAliases() const
{
    return m_dynamicData ? m_dynamicData->m_keywordAliases : std::vector<QString>();
}

//--------------------------------------------------------------------------------------------------
/// Default validation returns empty string (valid). Override in derived classes to implement
/// custom validation logic. Empty QString means valid, non-empty QString contains error message.
//--------------------------------------------------------------------------------------------------
QString PdmFieldHandle::validate() const
{
    return executeCustomValidation();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void PdmFieldHandle::setCustomValidationCallback( std::function<QString()> callback )
{
    getOrCreateDynamicData().m_customValidationCallback = std::move( callback );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
QString PdmFieldHandle::executeCustomValidation() const
{
    if ( m_dynamicData && m_dynamicData->m_customValidationCallback )
    {
        return m_dynamicData->m_customValidationCallback();
    }
    return QString();
}

//--------------------------------------------------------------------------------------------------
/// Convenience method to check if field is valid.
//--------------------------------------------------------------------------------------------------
bool PdmFieldHandle::isValid() const
{
    return validate().isEmpty();
}

// These two functions can be used when PdmCore is used standalone without PdmUi/PdmXml
/*
PdmUiFieldHandle* PdmFieldHandle::uiCapability()
{
    return NULL;
}

PdmXmlFieldHandle* PdmFieldHandle::xmlCapability()
{
    return NULL;
}
*/

} // End of namespace caf
