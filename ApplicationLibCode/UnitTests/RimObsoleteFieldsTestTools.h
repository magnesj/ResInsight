#pragma once

#include "gtest/gtest.h"

#include "RimProject.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <QString>

#include <memory>

namespace RimObsoleteTestTools
{
//--------------------------------------------------------------------------------------------------
/// Pretends the project was saved by the given version while an object is read
//--------------------------------------------------------------------------------------------------
class ScopedProjectFileVersion
{
public:
    explicit ScopedProjectFileVersion( const QString& version )
    {
        m_field = dynamic_cast<caf::PdmField<QString>*>( RimProject::current()->findField( "ProjectFileVersionString" ) );
        EXPECT_TRUE( m_field != nullptr );
        if ( !m_field ) return;

        m_originalVersion = m_field->value();
        m_field->setValue( version );
    }

    ~ScopedProjectFileVersion()
    {
        if ( m_field ) m_field->setValue( m_originalVersion );
    }

private:
    caf::PdmField<QString>* m_field = nullptr;
    QString                 m_originalVersion;
};

//--------------------------------------------------------------------------------------------------
/// Reads an object from legacy XML and runs the same post-read steps as a project load
//--------------------------------------------------------------------------------------------------
template <typename T>
std::unique_ptr<T> readLegacyObject( const QString& xml )
{
    auto object = std::make_unique<T>();
    object->xmlCapability()->readObjectFromXmlString( xml, caf::PdmDefaultObjectFactory::instance() );
    object->xmlCapability()->resolveReferencesRecursively();
    object->xmlCapability()->initAfterReadRecursively();
    return object;
}
} // namespace RimObsoleteTestTools