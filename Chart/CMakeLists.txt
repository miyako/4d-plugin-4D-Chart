cmake_minimum_required(VERSION 3.21)

set(PLUGIN_NAME "Chart" CACHE STRING "Plugin name")
if(CMAKE_HOST_WIN32 AND NOT DEFINED CMAKE_TOOLCHAIN_FILE AND NOT CT_USE_MSVC)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows-clangcl.cmake")
endif()
project(${PLUGIN_NAME} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_C_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../VERSION" PLUGIN_VERSION)
string(STRIP "${PLUGIN_VERSION}" PLUGIN_VERSION)
if(NOT PLUGIN_VERSION MATCHES "^(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)\\.(0|[1-9][0-9]*)$")
    message(FATAL_ERROR "VERSION must be a numeric semantic version")
endif()

set(SDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../4D-Plugin-SDK/4D Plugin API")
set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/imgui")
if(WIN32)
    # Static CRT: the 4DX may import only operating-system DLLs.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    add_compile_options(/utf-8 /EHsc /permissive- /Zc:__cplusplus)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()
if(APPLE)
    set(CMAKE_C_VISIBILITY_PRESET hidden)
    set(CMAKE_CXX_VISIBILITY_PRESET hidden)
    set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
endif()

include(cmake/Skia.cmake)

# --------------------------------------------------------------------------------------------
# Chart core: document model, layout, persistence. No SDK, ImGui or Skia dependency.
add_library(chart_core STATIC
    src/core/Color.cpp
    src/core/Document.cpp
    src/core/Format.cpp
    src/core/Json.cpp
    src/core/Layout.cpp
    src/core/Api.cpp)
target_include_directories(chart_core PUBLIC src)

# Rendering and export (Skia).
add_library(chart_render STATIC src/render/SkiaRenderer.cpp)
target_link_libraries(chart_render PUBLIC chart_core skia)

option(CT_BUILD_PLUGIN "Build the interactive layer and the 4D plugin" ON)

# --------------------------------------------------------------------------------------------
# Native tests (no 4D runtime required).
enable_testing()
add_executable(chart_tests tests/core_tests.cpp tests/render_tests.cpp tests/test_main.cpp)
target_include_directories(chart_tests PRIVATE tests)
target_link_libraries(chart_tests PRIVATE chart_render)
add_test(NAME chart_tests COMMAND chart_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

if(NOT CT_BUILD_PLUGIN)
    return()
endif()

# Interactive presentation layer (Dear ImGui).
add_library(chart_ui STATIC
    src/ui/Editor.cpp
    src/ui/ImGuiSkia.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp)
target_include_directories(chart_ui PUBLIC "${IMGUI_DIR}")
target_compile_definitions(chart_ui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS
    IMGUI_DISABLE_WIN32_DEFAULT_CLIPBOARD_FUNCTIONS IMGUI_DISABLE_WIN32_DEFAULT_IME_FUNCTIONS
    IMGUI_DISABLE_OSX_FUNCTIONS)
target_link_libraries(chart_ui PUBLIC chart_render)

add_executable(editor_tests tests/editor_tests.cpp tests/test_main.cpp)
target_include_directories(editor_tests PRIVATE tests)
target_link_libraries(editor_tests PRIVATE chart_ui)
add_test(NAME editor_tests COMMAND editor_tests WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

# --------------------------------------------------------------------------------------------
# 4D plugin
set(PLUGIN_SOURCES
    src/plugin/Chart-4dplugin.cpp
    src/plugin/Commands.cpp
    src/plugin/Plugin.cpp
    src/plugin/Host.cpp
    src/plugin/PluginArea.cpp
    "${SDK_DIR}/4DPluginAPI.c")
if(APPLE)
    list(APPEND PLUGIN_SOURCES src/plugin/HostMac.mm)
endif()
set(PLUGIN_HEADERS "${SDK_DIR}/4DPluginAPI.h" "${SDK_DIR}/EntryPoints.h"
    "${SDK_DIR}/PublicTypes.h" "${SDK_DIR}/PrivateTypes.h" "${SDK_DIR}/Flags.h")
set(PLUGIN_RESOURCES manifest.json constants.xlf)

if(APPLE)
    enable_language(OBJCXX)
    add_library(${PLUGIN_NAME} MODULE ${PLUGIN_SOURCES} ${PLUGIN_HEADERS} ${PLUGIN_RESOURCES})
    set_target_properties(${PLUGIN_NAME} PROPERTIES
        BUNDLE TRUE
        BUNDLE_EXTENSION bundle
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist.in"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.4d.chart"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PLUGIN_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PLUGIN_VERSION}"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${PLUGIN_NAME}-test/Plugins"
        LIBRARY_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}/${PLUGIN_NAME}-test/Plugins"
        LIBRARY_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}/${PLUGIN_NAME}-test/Plugins")
    set_source_files_properties(${PLUGIN_RESOURCES} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_link_libraries(${PLUGIN_NAME} PRIVATE "-framework CoreGraphics" "-framework CoreFoundation"
        "-framework AppKit" "-framework PDFKit" "-framework ApplicationServices" "-Wl,-dead_strip" "-Wl,-exported_symbol,_FourDPackex")
elseif(WIN32)
    add_library(${PLUGIN_NAME} SHARED ${PLUGIN_SOURCES} ${PLUGIN_HEADERS})
    set(PLUGIN_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${PLUGIN_NAME}-test/Plugins/${PLUGIN_NAME}/Contents/Windows64")
    set(RESOURCE_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/${PLUGIN_NAME}-test/Plugins/${PLUGIN_NAME}/Contents/Resources")
    set_target_properties(${PLUGIN_NAME} PROPERTIES
        SUFFIX ".4DX"
        LINK_FLAGS "/DEF:\"${SDK_DIR}/4DPluginAPI.def\" /OPT:REF /OPT:ICF"
        RUNTIME_OUTPUT_DIRECTORY "${PLUGIN_OUT_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${PLUGIN_OUT_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PLUGIN_OUT_DIR}")
    add_custom_command(TARGET ${PLUGIN_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "${RESOURCE_OUT_DIR}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/constants.xlf" "${RESOURCE_OUT_DIR}")
    target_link_libraries(${PLUGIN_NAME} PRIVATE user32 gdi32 advapi32 comdlg32 imm32)
    # Passed through a response file: the Visual Studio generator turns a literal /MAP into
    # GenerateMapFile/MapFileName project settings, which the ClangCL toolset drops.
    file(TO_NATIVE_PATH "${CMAKE_BINARY_DIR}/Chart.map" CHART_MAP_NATIVE)
    file(WRITE "${CMAKE_BINARY_DIR}/linkmap.rsp" "/MAP:\"${CHART_MAP_NATIVE}\"\n")
    target_link_options(${PLUGIN_NAME} PRIVATE "@${CMAKE_BINARY_DIR}/linkmap.rsp")
    add_custom_command(TARGET ${PLUGIN_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            "-DCANDIDATES=${PLUGIN_OUT_DIR}/${PLUGIN_NAME}.map;$<TARGET_FILE_DIR:${PLUGIN_NAME}>/${PLUGIN_NAME}.map"
            "-DDESTINATION=${CMAKE_BINARY_DIR}/Chart.map"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/CollectMap.cmake")
else()
    message(FATAL_ERROR "Only macOS and Windows plugins are supported")
endif()

target_include_directories(${PLUGIN_NAME} PRIVATE "${SDK_DIR}" src)
set_source_files_properties("${SDK_DIR}/4DPluginAPI.c" PROPERTIES LANGUAGE CXX)
target_compile_definitions(${PLUGIN_NAME} PRIVATE UNICODE _UNICODE)
target_link_libraries(${PLUGIN_NAME} PRIVATE chart_ui)

# The statically linked third-party code must match the declared license notices.
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    if(APPLE)
        set(CLOSURE_INPUT "$<TARGET_FILE:${PLUGIN_NAME}>")
    else()
        set(CLOSURE_INPUT "${CMAKE_BINARY_DIR}/Chart.map" "--search" "${CMAKE_BINARY_DIR}")
    endif()
    add_test(NAME link_closure COMMAND "${Python3_EXECUTABLE}"
             "${CMAKE_CURRENT_SOURCE_DIR}/../tools/check_link_closure.py" ${CLOSURE_INPUT})
endif()
