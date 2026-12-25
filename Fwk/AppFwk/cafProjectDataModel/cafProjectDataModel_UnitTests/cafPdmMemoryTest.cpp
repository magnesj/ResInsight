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
#include "cafPdmField.h"
#include "cafPdmObject.h"
#include "cafPdmPtrField.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <vector>

#if defined( _WIN32 )
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined( __GLIBC__ )
#include <malloc.h>

// The sanitizers replace the allocator, and mallinfo2 has no information about the memory in use
#if defined( __SANITIZE_ADDRESS__ ) || defined( __SANITIZE_THREAD__ )
#define CAF_HAS_SANITIZER_ALLOCATOR
#elif defined( __has_feature )
#if __has_feature( address_sanitizer ) || __has_feature( thread_sanitizer ) || __has_feature( memory_sanitizer )
#define CAF_HAS_SANITIZER_ALLOCATOR
#endif
#endif

#if __GLIBC_PREREQ( 2, 33 ) && !defined( CAF_HAS_SANITIZER_ALLOCATOR )
#define CAF_HAS_MALLINFO2
#endif
#endif

namespace
{
struct HeapSnapshot
{
    // Number of live allocations is not available from mallinfo2
    std::optional<double> count;
    double                bytes = 0.0;
};

//--------------------------------------------------------------------------------------------------
/// Live allocations in the process heap. Includes allocations done by Qt using malloc, which are not
/// visible when overriding operator new.
//--------------------------------------------------------------------------------------------------
std::optional<HeapSnapshot> takeHeapSnapshot()
{
#if defined( _WIN32 )
    HANDLE heap = GetProcessHeap();
    if ( !HeapLock( heap ) ) return std::nullopt;

    size_t             count = 0;
    size_t             bytes = 0;
    PROCESS_HEAP_ENTRY entry = {};
    while ( HeapWalk( heap, &entry ) )
    {
        if ( entry.wFlags & PROCESS_HEAP_ENTRY_BUSY )
        {
            count++;
            bytes += entry.cbData;
        }
    }
    const bool isCompleted = GetLastError() == ERROR_NO_MORE_ITEMS;
    HeapUnlock( heap );

    if ( !isCompleted ) return std::nullopt;
    return HeapSnapshot{ static_cast<double>( count ), static_cast<double>( bytes ) };
#elif defined( CAF_HAS_MALLINFO2 )
    return HeapSnapshot{ std::nullopt, static_cast<double>( mallinfo2().uordblks ) };
#else
    return std::nullopt;
#endif
}

//--------------------------------------------------------------------------------------------------
/// Average live heap use per instance, including the instance itself
//--------------------------------------------------------------------------------------------------
template <typename ObjectType>
std::optional<HeapSnapshot> measureObject( size_t instanceCount )
{
    // Make sure data shared between instances is not part of the measurement
    {
        ObjectType warmUp;
    }

    std::vector<std::unique_ptr<ObjectType>> objects;
    objects.reserve( instanceCount );

    const auto before = takeHeapSnapshot();
    for ( size_t i = 0; i < instanceCount; i++ )
    {
        objects.push_back( std::make_unique<ObjectType>() );
    }
    const auto after = takeHeapSnapshot();

    if ( !before || !after ) return std::nullopt;

    HeapSnapshot result;
    result.bytes = ( after->bytes - before->bytes ) / instanceCount;
    if ( before->count && after->count ) result.count = ( *after->count - *before->count ) / instanceCount;
    return result;
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
void printRow( const char* name, const HeapSnapshot& use )
{
    if ( use.count )
        printf( "  %-28s %10.2f %12.1f\n", name, *use.count, use.bytes );
    else
        printf( "  %-28s %10s %12.1f\n", name, "n/a", use.bytes );
}

constexpr int FIELD_COUNT = 10;

// Regression budgets for one field. Reduce these when the memory use is improved.
constexpr double MAX_ALLOCATIONS_PER_FIELD = 2.5;
constexpr double MAX_BYTES_PER_FIELD       = 350.0;

//--------------------------------------------------------------------------------------------------
/// Containers in MSVC debug builds do additional allocations to support iterator debugging
//--------------------------------------------------------------------------------------------------
constexpr bool isBudgetValid()
{
#if defined( _ITERATOR_DEBUG_LEVEL ) && _ITERATOR_DEBUG_LEVEL > 0
    return false;
#else
    return true;
#endif
}

enum class MemoryTestEnum
{
    FIRST,
    SECOND
};

} // namespace

namespace caf
{
template <>
void AppEnum<MemoryTestEnum>::setUp()
{
    addItem( MemoryTestEnum::FIRST, "FIRST", "First" );
    addItem( MemoryTestEnum::SECOND, "SECOND", "Second" );
    setDefault( MemoryTestEnum::FIRST );
}
} // namespace caf

class MemoryTestEmpty : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    MemoryTestEmpty() { CAF_PDM_InitObject( "Memory Test Empty" ); }
};
CAF_PDM_SOURCE_INIT( MemoryTestEmpty, "MemoryTestEmpty" );

// Object with FIELD_COUNT fields of the same type. The type is the last argument, as it can contain commas.
#define MEMORY_TEST_OBJECT( ClassName, ... )                                   \
    class ClassName : public caf::PdmObject                                    \
    {                                                                          \
        CAF_PDM_HEADER_INIT;                                                   \
                                                                               \
    public:                                                                    \
        ClassName()                                                            \
        {                                                                      \
            CAF_PDM_InitObject( #ClassName );                                  \
            CAF_PDM_InitFieldNoDefault( &m_fields[0], "TestField0", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[1], "TestField1", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[2], "TestField2", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[3], "TestField3", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[4], "TestField4", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[5], "TestField5", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[6], "TestField6", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[7], "TestField7", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[8], "TestField8", "Field" ); \
            CAF_PDM_InitFieldNoDefault( &m_fields[9], "TestField9", "Field" ); \
        }                                                                      \
                                                                               \
        __VA_ARGS__ m_fields[FIELD_COUNT];                                     \
    };                                                                         \
    CAF_PDM_SOURCE_INIT( ClassName, #ClassName )

MEMORY_TEST_OBJECT( MemoryTestDouble, caf::PdmField<double> );
MEMORY_TEST_OBJECT( MemoryTestInt, caf::PdmField<int> );
MEMORY_TEST_OBJECT( MemoryTestBool, caf::PdmField<bool> );
MEMORY_TEST_OBJECT( MemoryTestString, caf::PdmField<QString> );
MEMORY_TEST_OBJECT( MemoryTestAppEnum, caf::PdmField<caf::AppEnum<MemoryTestEnum>> );
MEMORY_TEST_OBJECT( MemoryTestVector, caf::PdmField<std::vector<double>> );
MEMORY_TEST_OBJECT( MemoryTestChild, caf::PdmChildField<MemoryTestEmpty*> );
MEMORY_TEST_OBJECT( MemoryTestChildArray, caf::PdmChildArrayField<MemoryTestEmpty*> );
MEMORY_TEST_OBJECT( MemoryTestPtr, caf::PdmPtrField<MemoryTestEmpty*> );

class MemoryTestMixed : public caf::PdmObject
{
    CAF_PDM_HEADER_INIT;

public:
    MemoryTestMixed()
    {
        CAF_PDM_InitObject( "Memory Test Mixed", ":/icon.png", "Tooltip", "WhatsThis" );
        CAF_PDM_InitField( &m_double, "DoubleField", 1.0, "Double", "", "Tooltip", "WhatsThis" );
        CAF_PDM_InitField( &m_int, "IntField", 1, "Int" );
        CAF_PDM_InitField( &m_bool, "BoolField", true, "Bool" );
        CAF_PDM_InitField( &m_string, "StringField", QString(), "String" );
        CAF_PDM_InitField( &m_enum, "EnumField", MemoryTestEnum::SECOND, "Enum" );
        CAF_PDM_InitFieldNoDefault( &m_vector, "VectorField", "Vector" );
        CAF_PDM_InitFieldNoDefault( &m_child, "ChildField", "Child" );
        CAF_PDM_InitFieldNoDefault( &m_childArray, "ChildArrayField", "Child Array" );
        CAF_PDM_InitFieldNoDefault( &m_ptr, "PtrField", "Ptr" );
    }

    caf::PdmField<double>                       m_double;
    caf::PdmField<int>                          m_int;
    caf::PdmField<bool>                         m_bool;
    caf::PdmField<QString>                      m_string;
    caf::PdmField<caf::AppEnum<MemoryTestEnum>> m_enum;
    caf::PdmField<std::vector<double>>          m_vector;
    caf::PdmChildField<MemoryTestEmpty*>        m_child;
    caf::PdmChildArrayField<MemoryTestEmpty*>   m_childArray;
    caf::PdmPtrField<MemoryTestEmpty*>          m_ptr;
};
CAF_PDM_SOURCE_INIT( MemoryTestMixed, "MemoryTestMixed" );

namespace
{
//--------------------------------------------------------------------------------------------------
/// Average use for one field, where the cost of an object without fields is subtracted
//--------------------------------------------------------------------------------------------------
template <typename ObjectType>
void measureField( const char* name, const HeapSnapshot& emptyObject )
{
    const auto object = measureObject<ObjectType>( 1000 );
    ASSERT_TRUE( object.has_value() );

    HeapSnapshot field;
    field.bytes = ( object->bytes - emptyObject.bytes ) / FIELD_COUNT;
    if ( object->count && emptyObject.count ) field.count = ( *object->count - *emptyObject.count ) / FIELD_COUNT;

    printRow( name, field );

    if ( !isBudgetValid() ) return;
    EXPECT_LE( field.bytes, MAX_BYTES_PER_FIELD ) << name;
    if ( field.count )
    {
        EXPECT_LE( *field.count, MAX_ALLOCATIONS_PER_FIELD ) << name;
    }
}
} // namespace

//--------------------------------------------------------------------------------------------------
/// Verify the measurement tool using a known number of allocations
//--------------------------------------------------------------------------------------------------
TEST( PdmMemoryTest, HeapSnapshot )
{
    const size_t       allocationCount = 1000;
    const size_t       allocationSize  = 100;
    std::vector<void*> allocations( allocationCount, nullptr );

    const auto before = takeHeapSnapshot();
    if ( !before ) GTEST_SKIP() << "Heap measurement is not supported on this platform";

    for ( auto& a : allocations )
    {
        a = malloc( allocationSize );
    }
    const auto after = takeHeapSnapshot();
    for ( auto a : allocations )
    {
        free( a );
    }

    ASSERT_TRUE( after.has_value() );
    EXPECT_GE( after->bytes - before->bytes, 1.0 * allocationCount * allocationSize );
    EXPECT_LE( after->bytes - before->bytes, 2.0 * allocationCount * allocationSize );
    if ( before->count )
    {
        EXPECT_NEAR( *after->count - *before->count, allocationCount, 10 );
    }
}

//--------------------------------------------------------------------------------------------------
///
//--------------------------------------------------------------------------------------------------
TEST( PdmMemoryTest, MemoryPerField )
{
    const auto empty = measureObject<MemoryTestEmpty>( 1000 );
    if ( !empty ) GTEST_SKIP() << "Heap measurement is not supported on this platform";

    printf( "  %-28s %10s\n", "sizeof", "bytes" );
    printf( "  %-28s %10zu\n", "PdmObject", sizeof( caf::PdmObject ) );
    printf( "  %-28s %10zu\n", "PdmFieldHandle", sizeof( caf::PdmFieldHandle ) );
    printf( "  %-28s %10zu\n", "PdmField<double>", sizeof( caf::PdmField<double> ) );
    printf( "  %-28s %10zu\n", "PdmField<QString>", sizeof( caf::PdmField<QString> ) );
    printf( "  %-28s %10zu\n", "PdmUiItem", sizeof( caf::PdmUiItem ) );
    printf( "  %-28s %10zu\n", "PdmFieldUiCap<double>", sizeof( caf::PdmFieldUiCap<caf::PdmField<double>> ) );
    printf( "  %-28s %10zu\n", "PdmFieldXmlCap<double>", sizeof( caf::PdmFieldXmlCap<caf::PdmField<double>> ) );

    printf( "\n  %-28s %10s %12s\n", "live heap use", "count", "bytes" );
    printRow( "object without fields", *empty );

    measureField<MemoryTestDouble>( "field double", *empty );
    measureField<MemoryTestInt>( "field int", *empty );
    measureField<MemoryTestBool>( "field bool", *empty );
    measureField<MemoryTestString>( "field QString", *empty );
    measureField<MemoryTestAppEnum>( "field AppEnum", *empty );
    measureField<MemoryTestVector>( "field std::vector<double>", *empty );
    measureField<MemoryTestChild>( "field PdmChildField", *empty );
    measureField<MemoryTestChildArray>( "field PdmChildArrayField", *empty );
    measureField<MemoryTestPtr>( "field PdmPtrField", *empty );
}

//--------------------------------------------------------------------------------------------------
/// The use per object must be independent of the number of objects
//--------------------------------------------------------------------------------------------------
TEST( PdmMemoryTest, MemoryPerObjectManyInstances )
{
    const auto few = measureObject<MemoryTestMixed>( 1000 );
    if ( !few ) GTEST_SKIP() << "Heap measurement is not supported on this platform";

    const auto many = measureObject<MemoryTestMixed>( 10000 );
    ASSERT_TRUE( many.has_value() );

    printf( "  %-28s %10s %12s\n", "live heap use", "count", "bytes" );
    printRow( "9 mixed fields, 1000 obj", *few );
    printRow( "9 mixed fields, 10000 obj", *many );

    EXPECT_NEAR( few->bytes, many->bytes, 0.02 * few->bytes );
    if ( few->count )
    {
        EXPECT_NEAR( *few->count, *many->count, 0.02 * *few->count );
    }
}

//--------------------------------------------------------------------------------------------------
/// Strings identical for all instances must share the same buffer
//--------------------------------------------------------------------------------------------------
TEST( PdmMemoryTest, StringsAreSharedBetweenInstances )
{
    MemoryTestMixed a;
    MemoryTestMixed b;

    const auto fieldsA = a.fields();
    const auto fieldsB = b.fields();
    ASSERT_EQ( size_t( 9 ), fieldsA.size() );
    ASSERT_EQ( fieldsA.size(), fieldsB.size() );

    const QString classKeyword = MemoryTestMixed::classKeywordStatic();
    for ( size_t i = 0; i < fieldsA.size(); i++ )
    {
        const QString keyword = fieldsA[i]->keyword();
        EXPECT_FALSE( keyword.isEmpty() );
        EXPECT_EQ( keyword.constData(), fieldsB[i]->keyword().constData() ) << keyword.toStdString();

        EXPECT_EQ( classKeyword, fieldsA[i]->ownerClass() );
        EXPECT_EQ( classKeyword.constData(), fieldsA[i]->ownerClass().constData() ) << keyword.toStdString();
        EXPECT_EQ( classKeyword.constData(), fieldsB[i]->ownerClass().constData() ) << keyword.toStdString();

        const QString dataTypeName = fieldsA[i]->xmlCapability()->dataTypeName();
        EXPECT_FALSE( dataTypeName.isEmpty() );
        EXPECT_EQ( dataTypeName.constData(), fieldsB[i]->xmlCapability()->dataTypeName().constData() )
            << keyword.toStdString();
    }
}
