set(SOURCE_GROUP_SOURCE_FILES
    ${CMAKE_CURRENT_LIST_DIR}/RimAnnotationCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimAsciiDataCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimCellEdgeColors_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimCellFilterCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEclipseCase_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEclipseCellColors_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEclipseStatisticsCase_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEclipseView_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEnsembleCurveFilter_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimEnsembleCurveSet_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimFaultInViewCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimFileWellPath_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimFishbones_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimFractureTemplateCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimGridCalculation_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimGridTimeHistoryCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimMainPlotCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimObservedFmuRftData_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimObsoleteTools.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimOilField_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimPerforationInterval_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimPlotCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimPolygonCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimPolygonFilter_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimProject_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimRegularLegendConfig_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimStatisticsContourMap_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimStimPlanFractureTemplate_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimStimPlanModelTemplateCollection_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimSummaryCurve_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimSummaryPlot_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimSummaryTable_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellEventWellSpec_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellLogTrack_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPath_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPathCompletions_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPathCompletionSettings_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPathTarget_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellPltPlot_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellRftEnsembleCurveSet_obsolete.cpp
    ${CMAKE_CURRENT_LIST_DIR}/RimWellRftPlot_obsolete.cpp
)

list(APPEND CODE_SOURCE_FILES ${SOURCE_GROUP_SOURCE_FILES})

source_group("ProjectDataModel\\Obsolete" FILES ${SOURCE_GROUP_SOURCE_FILES})
