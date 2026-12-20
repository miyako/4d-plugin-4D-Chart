# Renders the site's gallery and screenshots with the plugin's own document model, Skia renderer
# and editor (the same static libraries the plugin links). Built by site/scripts/render-gallery.sh.
cmake_minimum_required(VERSION 3.21)
project(ChartGallery LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The plugin's targets come from its own CMakeLists; only render_gallery and its dependencies
# (chart_core, chart_render, chart_ui) are built, never the plugin bundle.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../Chart" chart EXCLUDE_FROM_ALL)

add_executable(render_gallery render_gallery.cpp)
target_link_libraries(render_gallery PRIVATE chart_ui)
