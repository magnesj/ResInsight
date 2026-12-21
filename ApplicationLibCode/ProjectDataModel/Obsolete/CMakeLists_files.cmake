set(SOURCE_GROUP_SOURCE_FILES
    ${CMAKE_CURRENT_LIST_DIR}/RimObsoleteTools.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimAsciiDataCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimGridTimeHistoryCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimPlotCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimProject_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimSummaryCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPathTarget_obsolete.cpp
)

list(APPEND CODE_SOURCE_FILES ${SOURCE_GROUP_SOURCE_FILES})

source_group("ProjectDataModel\\Obsolete" FILES ${SOURCE_GROUP_SOURCE_FILES})
