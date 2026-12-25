//##################################################################################################
//
//   Custom Visualization Core library
//   Copyright (C) 2026- Ceetron Solutions AS
//
//   This library may be used under the terms of either the GNU General Public License or
//   the GNU Lesser General Public License as follows:
//
//   GNU General Public License Usage
//   This library is free software: you can redistribute it and/or modify
//   it under the terms of the GNU General Public License as published by
//   the Free Software Foundation, either version 3 of the License, or
//   (at your option) any later version.
//
//   This library is distributed in the hope that it will be useful, but WITHOUT ANY
//   WARRANTY; without even the implied warranty of MERCHANTABILITY or
//   FITNESS FOR A PARTICULAR PURPOSE.
//
//   See the GNU General Public License at <<http://www.gnu.org/licenses/gpl.html>>
//   for more details.
//
//   GNU Lesser General Public License Usage
//   This library is free software; you can redistribute it and/or modify
//   it under the terms of the GNU Lesser General Public License as published by
//   the Free Software Foundation; either version 2.1 of the License, or
//   (at your option) any later version.
//
//   This library is distributed in the hope that it will be useful, but WITHOUT ANY
//   WARRANTY; without even the implied warranty of MERCHANTABILITY or
//   FITNESS FOR A PARTICULAR PURPOSE.
//
//   See the GNU Lesser General Public License at <<http://www.gnu.org/licenses/lgpl-2.1.html>>
//   for more details.
//
//##################################################################################################

#include "gtest/gtest.h"

#include "cafAppEnum.h"
#include "cafPdmChildArrayField.h"
#include "cafPdmChildField.h"
#include "cafPdmDocument.h"
#include "cafPdmField.h"
#include "cafPdmObject.h"
#include "cafPdmPointer.h"
#include "cafPdmPtrField.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace
{
enum class PerformanceTestEnum
{
    FIRST,
    SECOND
};
} // namespace

namespace caf
{
template <>
void AppEnum<PerformanceTestEnum>::setUp()
{
    addItem( PerformanceTestEnum::FIRST, "FIRST", "First" );
    addItem( PerformanceTestEnum::SECOND, "SECOND", "Second" );
    setDefault( PerformanceTestEnum::FIRST );
}
} // namespace caf

class PerformanceTestItem : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    PerformanceTestItem()
    {
        CAF_PDM_InitObject( "Item", ":/icon.png", "Tooltip", "WhatsThis" );
        CAF_PDM_InitField( &m_name, "Name", QString( "Item" ), "Name" );
        CAF_PDM_InitField( &m_isChecked, "IsChecked", true, "Is Checked" );
        CAF_PDM_InitField( &m_minimum, "Minimum", 0.0, "Minimum" );
        CAF_PDM_InitField( &m_maximum, "Maximum", 1.0, "Maximum", "", "Tooltip", "WhatsThis" );
        CAF_PDM_InitField( &m_count, "Count", 1, "Count" );
        CAF_PDM_InitField( &m_type, "Type", PerformanceTestEnum::SECOND, "Type" );
        CAF_PDM_InitFieldNoDefault( &m_values, "Values", "Values" );
        CAF_PDM_InitFieldNoDefault( &m_reference, "Reference", "Reference" );
    }

private:
    caf::PdmField<QString>                           m_name;
    caf::PdmField<bool>                              m_isChecked;
    caf::PdmField<double>                            m_minimum;
    caf::PdmField<double>                            m_maximum;
    caf::PdmField<int>                               m_count;
    caf::PdmField<caf::AppEnum<PerformanceTestEnum>> m_type;
    caf::PdmField<std::vector<double>>               m_values;
    caf::PdmPtrField<PerformanceTestItem*>           m_reference;
};
CAF_PDM_SOURCE_INIT( PerformanceTestItem, "PerformanceTestItem" );

class PerformanceTestGroup : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    PerformanceTestGroup()
    {
        CAF_PDM_InitObject( "Group" );
        CAF_PDM_InitField( &m_name, "Name", QString( "Group" ), "Name" );
        CAF_PDM_InitFieldNoDefault( &m_settings, "Settings", "Settings" );
        CAF_PDM_InitFieldNoDefault( &m_items, "Items", "Items" );
        m_settings = new PerformanceTestItem;
    }

    void addItem() { m_items.push_back( new PerformanceTestItem ); }

private:
    caf::PdmField<QString>                        m_name;
    caf::PdmChildField<PerformanceTestItem*>      m_settings;
    caf::PdmChildArrayField<PerformanceTestItem*> m_items;
};
CAF_PDM_SOURCE_INIT( PerformanceTestGroup, "PerformanceTestGroup" );

class PerformanceTestDocument : public caf::PdmDocument
{
    CAF_PDM_HEADER_INIT;

public:
    PerformanceTestDocument()
    {
        CAF_PDM_InitObject( "Document" );
        CAF_PDM_InitFieldNoDefault( &m_groups, "Groups", "Groups" );
    }

    void addGroups( int groupCount, int itemsPerGroup )
    {
        for ( int i = 0; i < groupCount; i++ )
        {
            auto group = new PerformanceTestGroup;
            m_groups.push_back( group );
            for ( int j = 0; j < itemsPerGroup; j++ )
            {
                group->addItem();
            }
        }
    }

private:
    caf::PdmChildArrayField<PerformanceTestGroup*> m_groups;
};
CAF_PDM_SOURCE_INIT( PerformanceTestDocument, "PerformanceTestDocument" );

namespace
{
struct DocumentSize
{
    const char* name;
    int         groupCount;
    int         itemsPerGroup;
    // A small document is too fast to be measured alone, so several documents are created in each measurement
    int documentCount;

    // The document, and for each group the group object, the settings object and the items
    size_t objectCount() const { return 1 + size_t( groupCount ) * ( 2 + itemsPerGroup ); }
};

void PrintTo( const DocumentSize& size, std::ostream* stream )
{
    *stream << size.name;
}

template <typename Function>
double measureSeconds( Function&& function )
{
    const auto start = std::chrono::steady_clock::now();
    function();
    return std::chrono::duration<double>( std::chrono::steady_clock::now() - start ).count();
}

//--------------------------------------------------------------------------------------------------
/// The property name is the format read by scripts/performance/run_perf_tests.py
//--------------------------------------------------------------------------------------------------
void recordSeconds( const std::string& metricName, double seconds )
{
    char text[32];
    snprintf( text, sizeof( text ), "%.9g", seconds );
    ::testing::Test::RecordProperty( "perf." + metricName + ".s", text );
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void recordTime( const std::string& metricName, double secondsPerDocument, size_t objectCount )
{
    recordSeconds( metricName, secondsPerDocument );

    printf( "[PERF] %-8s %8zu objects : %10.3f ms per document, %7.3f us per object\n",
            metricName.c_str(),
            objectCount,
            secondsPerDocument * 1.0e3,
            secondsPerDocument * 1.0e6 / objectCount );
}
} // namespace

class PdmDocumentPerformance : public ::testing::TestWithParam<DocumentSize>
{
};

//--------------------------------------------------------------------------------------------------
/// Time used to create and delete a document with all its objects. Use an optimized build.
///
/// Disabled by default. Run with
///   cafProjectDataModel_UnitTests --gtest_also_run_disabled_tests --gtest_filter=*PdmDocumentPerformance*
//--------------------------------------------------------------------------------------------------
TEST_P( PdmDocumentPerformance, DISABLED_Perf_CreateAndDelete )
{
    const auto size = GetParam();

    const int runCount      = 5;
    double    createSeconds = std::numeric_limits<double>::infinity();
    double    deleteSeconds = std::numeric_limits<double>::infinity();

    for ( int run = 0; run < runCount; run++ )
    {
        std::vector<std::unique_ptr<PerformanceTestDocument>> documents( size.documentCount );

        const double create = measureSeconds(
            [&]()
            {
                for ( auto& document : documents )
                {
                    document = std::make_unique<PerformanceTestDocument>();
                    document->addGroups( size.groupCount, size.itemsPerGroup );
                }
            } );

        caf::PdmPointer<caf::PdmObject> lastObject;
        {
            const auto objects = documents.back()->descendantsIncludingThisOfType<caf::PdmObject>();
            ASSERT_EQ( size.objectCount(), objects.size() );
            lastObject = objects.back();
        }
        ASSERT_TRUE( lastObject.notNull() );

        const double remove = measureSeconds( [&]() { documents.clear(); } );
        ASSERT_TRUE( lastObject.isNull() );

        createSeconds = std::min( createSeconds, create );
        deleteSeconds = std::min( deleteSeconds, remove );
    }

    recordTime( "create", createSeconds / size.documentCount, size.objectCount() );
    recordTime( "delete", deleteSeconds / size.documentCount, size.objectCount() );
}

INSTANTIATE_TEST_SUITE_P( DocumentSizes,
                          PdmDocumentPerformance,
                          ::testing::Values( DocumentSize{ "Small", 10, 8, 100 },
                                             DocumentSize{ "Medium", 100, 98, 1 },
                                             DocumentSize{ "Large", 500, 98, 1 } ),
                          []( const auto& info ) { return std::string( info.param.name ); } );

namespace
{
template <int FIELD_COUNT>
class FieldLookupObject : public caf::PdmObjectHandle
{
public:
    explicit FieldLookupObject( const std::vector<QString>& keywords )
    {
        // Same as in CAF_PDM_InitObject
        static std::atomic<size_t> fieldCount{ 0 };
        caf::PdmFieldCapacityScope capacityScope( this, fieldCount );

        for ( int i = 0; i < FIELD_COUNT; i++ )
        {
            addField( &m_fields[i], keywords[i] );
        }
    }

private:
    caf::PdmField<double> m_fields[FIELD_COUNT];
};

template <int FIELD_COUNT>
void measureFieldLookup()
{
    std::vector<QString> keywords;
    for ( int i = 0; i < FIELD_COUNT; i++ )
    {
        keywords.push_back( QString( "FieldKeyword%1" ).arg( i ) );
    }

    const int objectCount   = 1000;
    double    createSeconds = std::numeric_limits<double>::infinity();
    double    findSeconds   = std::numeric_limits<double>::infinity();

    for ( int run = 0; run < 10; run++ )
    {
        std::vector<std::unique_ptr<FieldLookupObject<FIELD_COUNT>>> objects( objectCount );

        createSeconds = std::min( createSeconds,
                                  measureSeconds(
                                      [&]()
                                      {
                                          for ( auto& object : objects )
                                          {
                                              object = std::make_unique<FieldLookupObject<FIELD_COUNT>>( keywords );
                                          }
                                      } ) );

        size_t foundCount = 0;
        findSeconds       = std::min( findSeconds,
                                measureSeconds(
                                    [&]()
                                    {
                                        for ( const auto& object : objects )
                                        {
                                            for ( const auto& keyword : keywords )
                                            {
                                                if ( object->findField( keyword ) ) foundCount++;
                                            }
                                        }
                                    } ) );
        ASSERT_EQ( size_t( objectCount * FIELD_COUNT ), foundCount );
    }

    const double createSecondsPerField = createSeconds / ( objectCount * FIELD_COUNT );
    const double findSecondsPerField   = findSeconds / ( objectCount * FIELD_COUNT );

    const std::string suffix = "_" + std::to_string( FIELD_COUNT ) + "_fields";
    recordSeconds( "create" + suffix, createSecondsPerField );
    recordSeconds( "find" + suffix, findSecondsPerField );

    printf( "[PERF] %3d fields : create %7.1f ns per field, find %7.1f ns per field\n",
            FIELD_COUNT,
            createSecondsPerField * 1.0e9,
            findSecondsPerField * 1.0e9 );
}
} // namespace

//--------------------------------------------------------------------------------------------------
/// Time used to register a field in an object, and to find a field from the keyword
//--------------------------------------------------------------------------------------------------
TEST( PdmFieldLookupPerformance, DISABLED_Perf_FindField )
{
    measureFieldLookup<10>();
    measureFieldLookup<50>();
    measureFieldLookup<100>();
}
