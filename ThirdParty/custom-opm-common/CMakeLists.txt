set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_definitions(
    "/wd4996 /wd4244 /wd4267 /wd4101 /wd4477 /wd4661 -D_USE_MATH_DEFINES"
  )
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /MP /permissive- /bigobj")
endif(MSVC)

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set(CMAKE_CXX_FLAGS
      "${CMAKE_CXX_FLAGS} -Wno-unused-parameter -Wno-switch -Wno-sign-compare -Wno-deprecated-copy -Wno-missing-field-initializers"
  )
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set(CMAKE_CXX_FLAGS
      "${CMAKE_CXX_FLAGS} -Wno-sign-compare -Wno-missing-field-initializers -Wno-deprecated-copy"
  )
endif()

# ResInsight builds a subset of opm-common. The opm-common CMakeLists is not
# used, as it requires the OPM build system. See update-procedure.md
project(custom-opm-common)

find_package(Boost)

set(OPM_COMMON_DIR ${CMAKE_CURRENT_SOURCE_DIR}/opm-common)
set(OPM_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)

include(FetchContent)
# opm-common includes <cjson/cJSON.h>. The opm-common module DownloadCjson uses
# a symlink to provide this, which requires special privileges on Windows
FetchContent_Declare(
  cjson
  DOWNLOAD_EXTRACT_TIMESTAMP ON
  URL https://github.com/DaveGamble/cJSON/archive/refs/tags/v1.7.16.tar.gz
  URL_HASH
    SHA512=3a894de03c33d89f1e7ee572418d5483c844d38e1e64aa4f6297ddaa01f4111f07601f8d26617b424b5af15d469e3955dae075d9f30b5c25e16ec348fdb06e6f
  SOURCE_SUBDIR unused
)
FetchContent_MakeAvailable(cjson)
configure_file(
  ${cjson_SOURCE_DIR}/cJSON.h ${OPM_GENERATED_DIR}/cjson/cJSON.h COPYONLY
)

file(
  CONFIGURE
  OUTPUT
  ${OPM_GENERATED_DIR}/config.h
  CONTENT
  "#define HAVE_OPENMP 1\n#define HAVE_ECL_INPUT 1\n#define HAVE_DYNAMIC_BOOST_TEST 1\n"
)

add_definitions(-DFMT_HEADER_ONLY)

find_path(BOOST_SPIRIT_INCLUDE_DIRS "boost/spirit.hpp"
          HINTS ${Boost_INCLUDE_DIRS}
)

# ##############################################################################
# Keyword generator. The list of source files is read from opm-common
# ##############################################################################
file(READ ${OPM_COMMON_DIR}/GenerateKeywords.cmake genkw_cmake_content)
string(REGEX MATCH "SOURCES(.*)LIBRARIES" genkw_source_section
             "${genkw_cmake_content}"
)
string(REGEX MATCHALL "opm/[A-Za-z0-9_/]+\\.cpp" genkw_sources
             "${genkw_source_section}"
)
if(NOT genkw_sources)
  message(
    FATAL_ERROR "Unable to read genkw sources from GenerateKeywords.cmake"
  )
endif()
list(TRANSFORM genkw_sources PREPEND ${OPM_COMMON_DIR}/)

add_executable(genkw ${genkw_sources} ${cjson_SOURCE_DIR}/cJSON.c)
target_include_directories(
  genkw PRIVATE ${OPM_COMMON_DIR} ${OPM_GENERATED_DIR}
                ${BOOST_SPIRIT_INCLUDE_DIRS}
)
set_property(TARGET genkw PROPERTY FOLDER "Thirdparty/OPM")

# ##############################################################################
# Keyword generation
# ##############################################################################
include(${OPM_COMMON_DIR}/opm/input/eclipse/share/keywords/keyword_list.cmake)
set(keyword_files ${keywords})
list(TRANSFORM keyword_files
     PREPEND ${OPM_COMMON_DIR}/opm/input/eclipse/share/keywords/
)
configure_file(
  ${OPM_COMMON_DIR}/opm/input/eclipse/keyword_list.argv.in keyword_list.argv
)

set(generated_keyword_sources ${OPM_GENERATED_DIR}/ParserInit.cpp)
foreach(
  name
  A
  B
  C
  D
  E
  F
  G
  H
  I
  J
  K
  L
  M
  N
  O
  P
  Q
  R
  S
  T
  U
  V
  W
  X
  Y
  Z
)
  list(
    APPEND
    generated_keyword_sources
    ${OPM_GENERATED_DIR}/ParserKeywords/${name}.cpp
    ${OPM_GENERATED_DIR}/ParserKeywords/ParserInit${name}.cpp
    ${OPM_GENERATED_DIR}/ParserKeywords/Builtin${name}.cpp
  )
endforeach()

# CopyHeaders.cmake only copies files with changed content, to avoid rebuilds
add_custom_command(
  OUTPUT ${generated_keyword_sources}
  COMMAND ${CMAKE_COMMAND} -E make_directory
          ${OPM_GENERATED_DIR}/tmp_gen/ParserKeywords
  COMMAND
    genkw ${CMAKE_CURRENT_BINARY_DIR}/keyword_list.argv
    ${OPM_GENERATED_DIR}/tmp_gen/ParserKeywords
    ${OPM_GENERATED_DIR}/tmp_gen/ParserInit.cpp
    ${OPM_GENERATED_DIR}/tmp_gen/include/
    opm/input/eclipse/Parser/ParserKeywords
    ${OPM_GENERATED_DIR}/tmp_gen/TestKeywords.cpp
  COMMAND ${CMAKE_COMMAND} -DBASE_DIR=${OPM_GENERATED_DIR} -P
          ${OPM_COMMON_DIR}/CopyHeaders.cmake
  DEPENDS genkw ${keyword_files}
          ${OPM_COMMON_DIR}/opm/input/eclipse/share/keywords/keyword_list.cmake
  COMMENT "Generating opm-common keyword sources"
  VERBATIM
)

# ##############################################################################
# Library
# ##############################################################################
include(${OPM_COMMON_DIR}/CMakeLists_files.cmake)

set(opm_parser_source_files ${MAIN_SOURCE_FILES})
list(TRANSFORM opm_parser_source_files PREPEND ${OPM_COMMON_DIR}/)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 9.0)
    list(APPEND ADDITIONAL_LINK_LIBRARIES stdc++fs)
  endif()
endif()

add_library(
  ${PROJECT_NAME} STATIC
  ${opm_parser_source_files} ${generated_keyword_sources}
  ${cjson_SOURCE_DIR}/cJSON.c
)

target_link_libraries(custom-opm-common ${ADDITIONAL_LINK_LIBRARIES})

target_include_directories(
  custom-opm-common
  PUBLIC ${OPM_COMMON_DIR} ${OPM_GENERATED_DIR}
  PRIVATE ${BOOST_SPIRIT_INCLUDE_DIRS}
)
