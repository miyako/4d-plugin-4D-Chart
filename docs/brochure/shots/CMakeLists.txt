# Renders the brochure's product images with the plugin's own chart core, Skia renderer and
# Dear ImGui editor (the libraries the plugin links), headless. See ../build.py.
cmake_minimum_required(VERSION 3.21)
project(brochure_shots LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# The plugin's tree, excluded from "all": only the libraries this program links are built.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../Chart" chart EXCLUDE_FROM_ALL)
add_executable(brochure_shots shots.cpp)
target_include_directories(brochure_shots PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../../Chart/src")
target_link_libraries(brochure_shots PRIVATE chart_ui)
