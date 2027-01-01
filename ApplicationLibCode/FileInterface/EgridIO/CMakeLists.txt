project(EgridIO)

# Reading of EGRID files on top of the low level file access in opm-common. Keep
# this library independent of Qt and the visualization framework.
add_library(${PROJECT_NAME} STATIC RifEgridReader.h RifEgridReader.cpp)

target_include_directories(
  ${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(
  ${PROJECT_NAME} PRIVATE custom-opm-common ResInsightCommonSettings
)

set_property(TARGET ${PROJECT_NAME} PROPERTY FOLDER "FileInterface")
