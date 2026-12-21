#include "gtest/gtest.h"

#include "RimAsciiDataCurve.h"
#include "RimPlotCurveAppearance.h"
#include "RimProject.h"
#include "RimSummaryCurve.h"
#include "RimWellPathTarget.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmField.h"
#include "cafPdmObjectHandle.h"
#include "cafPdmXmlObjectHandle.h"

#include <memory>

namespace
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
///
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
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTest, WellPathTargetTargetTypeFixesAzimuthAndInclination )
{
    ScopedProjectFileVersion version( "2021.10.0" );

    auto target = readLegacyObject<RimWellPathTarget>( "<WellPathTarget><TargetType>POINT_AND_TANGENT</TargetType></WellPathTarget>" );

    auto* fixedAzimuth     = dynamic_cast<caf::PdmField<bool>*>( target->findField( "UseFixedAzimuth" ) );
    auto* fixedInclination = dynamic_cast<caf::PdmField<bool>*>( target->findField( "UseFixedInclination" ) );
    ASSERT_TRUE( fixedAzimuth != nullptr );
    ASSERT_TRUE( fixedInclination != nullptr );
    EXPECT_TRUE( fixedAzimuth->value() );
    EXPECT_TRUE( fixedInclination->value() );

    // The obsolete fields are never written back
    EXPECT_FALSE( target->xmlCapability()->writeObjectToXmlString().contains( "TargetType" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTest, WellPathTargetIgnoredForNewerFiles )
{
    ScopedProjectFileVersion version( "2026.06.0" );

    auto target = readLegacyObject<RimWellPathTarget>( "<WellPathTarget><TargetType>POINT_AND_TANGENT</TargetType></WellPathTarget>" );

    auto* fixedAzimuth = dynamic_cast<caf::PdmField<bool>*>( target->findField( "UseFixedAzimuth" ) );
    ASSERT_TRUE( fixedAzimuth != nullptr );
    EXPECT_FALSE( fixedAzimuth->value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTest, PlotCurveAppearanceAndNamingMovedFromBaseClassFields )
{
    ScopedProjectFileVersion version( "2021.01.0" );

    auto curve = readLegacyObject<RimSummaryCurve>( "<SummaryCurve><AutoName>true</AutoName><Thickness>7</Thickness></SummaryCurve>" );

    ASSERT_TRUE( curve->curveAppearance() != nullptr );
    EXPECT_EQ( 7, curve->curveAppearance()->lineThickness() );

    const QString xml = curve->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<CurveNamingMethod>AUTO</CurveNamingMethod>" ) ) << xml.toStdString();
    EXPECT_FALSE( xml.contains( "<AutoName>" ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTest, PlotCurveWithoutAutoNameBecomesCustomNamed )
{
    ScopedProjectFileVersion version( "2022.01.0" );

    auto curve = readLegacyObject<RimSummaryCurve>( "<SummaryCurve><AutoName>false</AutoName></SummaryCurve>" );

    const QString xml = curve->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( xml.contains( "<CurveNamingMethod>CUSTOM</CurveNamingMethod>" ) ) << xml.toStdString();
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimObsoleteFieldsTest, AsciiDataCurveTitleBecomesCustomName )
{
    ScopedProjectFileVersion version( "2024.06.0" );

    auto curve = readLegacyObject<RimAsciiDataCurve>(
        "<AsciiDataCurve><CurveNamingMethod>AUTO</CurveNamingMethod><Title>My old title</Title></AsciiDataCurve>" );

    EXPECT_TRUE( curve->xmlCapability()->writeObjectToXmlString().contains( "My old title" ) );
}
