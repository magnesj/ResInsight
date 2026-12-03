/////////////////////////////////////////////////////////////////////////////////
//
//  Copyright (C) 2026 Equinor ASA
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

#include "gtest/gtest.h"

#include "Cloud/RimSumoDataSource.h"
#include "Control/RiaControlVariableDefines.h"
#include "Control/RimControlValue.h"
#include "Control/RimControlVariableProvider.h"
#include "Control/RimControlVariableTools.h"
#include "Polygons/Cloud/RimPolygonCloudSource.h"
#include "Polygons/RimPolygonInViewCollection.h"

#include "RimEclipseView.h"
#include "RimRoffCaseSumo.h"

#include "cafPdmDefaultObjectFactory.h"
#include "cafPdmXmlObjectHandle.h"
#include "cafSignal.h"

#include <map>
#include <memory>

namespace
{
//--------------------------------------------------------------------------------------------------
/// Provider with a fixed set of variables
//--------------------------------------------------------------------------------------------------
class FakeProvider : public RimControlVariableProvider
{
public:
    std::vector<QString> controlVariableNames() const override
    {
        std::vector<QString> names;
        for ( const auto& [name, value] : values )
        {
            names.push_back( name );
        }
        return names;
    }

    std::optional<RimControlVariable> controlVariable( const QString& name ) const override
    {
        auto it = values.find( name );
        if ( it == values.end() ) return std::nullopt;
        return RimControlVariable{ it->second, {} };
    }

    std::map<QString, RimControlValue> values;
};

//--------------------------------------------------------------------------------------------------
/// Records the control variable names emitted by a view
//--------------------------------------------------------------------------------------------------
class NameRecorder : public caf::SignalObserver
{
public:
    void onChanged( const caf::SignalEmitter*, QString name ) { names.push_back( name ); }

    std::vector<QString> names;
};

std::unique_ptr<RimPolygonCloudSource> createSource( const QString& caseId, const QString& ensembleName, RimSumoDataSource* dataSource )
{
    dataSource->setCaseId( SumoCaseId( caseId ) );
    dataSource->setEnsembleName( ensembleName );

    auto source = std::make_unique<RimPolygonCloudSource>();
    source->setDataSource( dataSource );
    return source;
}
} // namespace

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, valueIsTyped )
{
    RimControlValue intValue( 12 );
    EXPECT_EQ( 12, intValue.toInt().value() );
    EXPECT_FALSE( intValue.toString().has_value() );
    EXPECT_FALSE( intValue.toBool().has_value() );

    RimControlValue textValue( QString( "abc" ) );
    EXPECT_EQ( QString( "abc" ), textValue.toString().value() );
    EXPECT_FALSE( textValue.toInt().has_value() );

    EXPECT_NE( intValue, textValue );
    EXPECT_EQ( intValue, RimControlValue( 12 ) );
    EXPECT_FALSE( RimControlValue().toInt().has_value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, toolsReadTypedValuesFromProvider )
{
    FakeProvider provider;
    provider.values[RiaControlVariableDefines::realization()] = RimControlValue( 3 );
    provider.values[RiaControlVariableDefines::ensembleId()]  = RimControlValue( QString( "e1" ) );

    EXPECT_EQ( 3, RimControlVariableTools::intValue( &provider, RiaControlVariableDefines::realization() ).value() );
    EXPECT_EQ( QString( "e1" ), RimControlVariableTools::stringValue( &provider, RiaControlVariableDefines::ensembleId() ).value() );

    // Wrong type and missing variable
    EXPECT_FALSE( RimControlVariableTools::stringValue( &provider, RiaControlVariableDefines::realization() ).has_value() );
    EXPECT_FALSE( RimControlVariableTools::intValue( &provider, "missing" ).has_value() );
    EXPECT_FALSE( RimControlVariableTools::intValue( nullptr, RiaControlVariableDefines::realization() ).has_value() );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, providerForFindsViewAncestor )
{
    auto view = std::make_unique<RimEclipseView>();

    EXPECT_EQ( nullptr, RimControlVariableTools::providerFor( nullptr ) );
    EXPECT_EQ( static_cast<const RimControlVariableProvider*>( view.get() ), RimControlVariableTools::providerFor( view.get() ) );
    EXPECT_EQ( static_cast<const RimControlVariableProvider*>( view.get() ),
               RimControlVariableTools::providerFor( view->polygonInViewCollection() ) );

    RimPolygonCloudSource orphan;
    EXPECT_EQ( nullptr, RimControlVariableTools::providerFor( &orphan ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, viewPublishesVariablesFromCase )
{
    auto sumoCase = std::make_unique<RimRoffCaseSumo>();
    sumoCase->setSumoCaseId( "case1" );
    sumoCase->setEnsembleName( "iter-0" );
    sumoCase->setRealization( 7 );

    EXPECT_EQ( 7, sumoCase->realizationNumber().value() );
    EXPECT_EQ( RimSumoDataSource::makeEnsembleId( "case1", "iter-0" ), sumoCase->ensembleId() );

    auto view = std::make_unique<RimEclipseView>();
    EXPECT_TRUE( view->controlVariableNames().empty() );
    EXPECT_FALSE( view->controlVariable( RiaControlVariableDefines::realization() ).has_value() );

    NameRecorder recorder;
    view->controlVariableChanged.connect( &recorder, &NameRecorder::onChanged );

    view->setEclipseCase( sumoCase.get() );

    EXPECT_EQ( 2u, view->controlVariableNames().size() );
    EXPECT_EQ( 2u, recorder.names.size() );

    auto realization = view->controlVariable( RiaControlVariableDefines::realization() );
    ASSERT_TRUE( realization.has_value() );
    EXPECT_EQ( 7, realization->value.toInt().value() );
    EXPECT_EQ( static_cast<caf::PdmObject*>( sumoCase.get() ), realization->origin.rawPtr() );

    auto ensembleId = view->controlVariable( RiaControlVariableDefines::ensembleId() );
    ASSERT_TRUE( ensembleId.has_value() );
    EXPECT_EQ( sumoCase->ensembleId(), ensembleId->value.toString().value() );

    view->setEclipseCase( nullptr );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, polygonSourceResolvesRealizationByEnsembleId )
{
    RimSumoDataSource dataSource;
    auto              source = createSource( "case1", "iter-0", &dataSource );

    FakeProvider provider;
    provider.values[RiaControlVariableDefines::realization()] = RimControlValue( 5 );
    provider.values[RiaControlVariableDefines::ensembleId()]  = RimControlValue( dataSource.ensembleId() );

    EXPECT_EQ( 5, source->resolveRealization( &provider ) );

    // Another ensemble of the same case, and another case
    provider.values[RiaControlVariableDefines::ensembleId()] = RimControlValue( RimSumoDataSource::makeEnsembleId( "case1", "iter-1" ) );
    EXPECT_EQ( -1, source->resolveRealization( &provider ) );
    provider.values[RiaControlVariableDefines::ensembleId()] = RimControlValue( RimSumoDataSource::makeEnsembleId( "case2", "iter-0" ) );
    EXPECT_EQ( -1, source->resolveRealization( &provider ) );

    // A second data source for the same ensemble matches too
    RimSumoDataSource otherDataSource;
    otherDataSource.setCaseId( SumoCaseId( "case1" ) );
    otherDataSource.setEnsembleName( "iter-0" );
    provider.values[RiaControlVariableDefines::ensembleId()] = RimControlValue( otherDataSource.ensembleId() );
    EXPECT_EQ( 5, source->resolveRealization( &provider ) );

    // Missing variables and no provider
    provider.values.erase( RiaControlVariableDefines::realization() );
    EXPECT_EQ( -1, source->resolveRealization( &provider ) );
    EXPECT_EQ( -1, source->resolveRealization( nullptr ) );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( RimControlVariable, useAutoRealizationSurvivesXmlRoundTrip )
{
    auto    sourceView = std::make_unique<RimEclipseView>();
    QString xml        = sourceView->xmlCapability()->writeObjectToXmlString();

    const QString checked   = "<UseAutoRealization>True </UseAutoRealization>";
    const QString unchecked = "<UseAutoRealization>False </UseAutoRealization>";
    ASSERT_TRUE( xml.contains( checked ) );
    xml.replace( checked, unchecked );

    auto readView = std::make_unique<RimEclipseView>();
    readView->xmlCapability()->readObjectFromXmlString( xml, caf::PdmDefaultObjectFactory::instance() );
    readView->xmlCapability()->resolveReferencesRecursively();
    readView->xmlCapability()->initAfterReadRecursively();

    const QString written = readView->xmlCapability()->writeObjectToXmlString();
    EXPECT_TRUE( written.contains( unchecked ) );
    EXPECT_FALSE( written.contains( checked ) );
}
