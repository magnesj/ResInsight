#pragma once

#include "cafPdmBase.h"
#include <QString>
#include <array>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace caf
{
class PdmObjectHandle;
class PdmUiFieldHandle;
class PdmXmlFieldHandle;

//==================================================================================================
/// Base class for all fields, making it possible to handle them generically
//==================================================================================================
class PdmFieldCapability;

class PdmFieldHandle
{
public:
    PdmFieldHandle() { m_ownerObject = nullptr; }
    virtual ~PdmFieldHandle();

    virtual void configureCapabilities();

    QString          keyword() const { return m_keyword; }
    bool             matchesKeyword( const QString& keyword ) const;
    PdmObjectHandle* ownerObject();
    QString          ownerClass() const;

    void                 registerKeywordAlias( const QString& alias );
    bool                 matchesKeywordAlias( const QString& keyword ) const;
    std::vector<QString> keywordAliases() const;

    // Child objects
    bool                                                hasChildren() const;
    [[nodiscard]] virtual std::vector<PdmObjectHandle*> children() const { return {}; }
    virtual void                                        removeChild( PdmObjectHandle* ) {}
    void                                                setOwnerClass( const QString& ownerClass );

    // Ptr referenced objects
    bool                                  hasPtrReferencedObjects() const;
    virtual std::vector<PdmObjectHandle*> ptrReferencedObjects() const { return {}; }

    // Capabilities
    void addCapability( PdmFieldCapability* capability, bool takeOwnership );

    std::vector<caf::PdmFieldCapability*> capabilities() const;

    template <typename CapabilityType>
    CapabilityType* capability();
    template <typename CapabilityType>
    const CapabilityType* capability() const;

    PdmUiFieldHandle*  uiCapability();
    PdmXmlFieldHandle* xmlCapability();

    // Validation
    virtual QString validate() const;
    bool            isValid() const;
    void            setCustomValidationCallback( std::function<QString()> callback );

protected:
    QString executeCustomValidation() const;
    bool    isInitializedByInitFieldMacro() const { return m_ownerObject != nullptr; }

private:
    PDM_DISABLE_COPY_AND_ASSIGN( PdmFieldHandle );

    friend class PdmObjectHandle; // Give access to m_ownerObject and set Keyword
    void             setKeyword( const QString& keyword );
    PdmObjectHandle* m_ownerObject;
    QString          m_ownerClass;

    QString m_keyword;

    // Data most fields never use. Allocated on first write.
    struct DynamicData
    {
        std::vector<QString>             m_keywordAliases;
        std::vector<PdmFieldCapability*> m_additionalCapabilities;
        std::vector<size_t>              m_notOwnedIndices; // Index in capabilities()
        std::function<QString()>         m_customValidationCallback;
    };
    DynamicData& getOrCreateDynamicData();

    // Room for the user interface, XML and scripting capabilities. Unused entries at the end are null, and
    // DynamicData::m_additionalCapabilities is used when the array is full.
    std::array<PdmFieldCapability*, 3> m_capabilities{};
    std::unique_ptr<DynamicData>       m_dynamicData;
};

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
template <typename CapabilityType>
CapabilityType* PdmFieldHandle::capability()
{
    return const_cast<CapabilityType*>( std::as_const( *this ).capability<CapabilityType>() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
template <typename CapabilityType>
const CapabilityType* PdmFieldHandle::capability() const
{
    for ( PdmFieldCapability* candidate : m_capabilities )
    {
        if ( auto capability = dynamic_cast<CapabilityType*>( candidate ) ) return capability;
    }

    if ( m_dynamicData )
    {
        for ( PdmFieldCapability* candidate : m_dynamicData->m_additionalCapabilities )
        {
            if ( auto capability = dynamic_cast<CapabilityType*>( candidate ) ) return capability;
        }
    }

    return nullptr;
}

} // End of namespace caf
