# Executável opcional para ver a GUI com dados de demonstração.
#
#   cmake -S tools/gui_preview -B build-preview -G Ninja
#   cmake --build build-preview --target gui_preview
#   ./build-preview/gui_preview --role mechanic
#
# Opções: --role mechanic|stockroom|customer|manager  --error  --shot arquivo.png
cmake_minimum_required(VERSION 3.25)
project(GuiPreview LANGUAGES CXX)

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH TOOLS_DIR)
cmake_path(GET TOOLS_DIR PARENT_PATH PROJECT_ROOT)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(BUILD_TESTING OFF)
add_subdirectory("${PROJECT_ROOT}/docker" components EXCLUDE_FROM_ALL)

add_executable(gui_preview preview.cpp)
target_link_libraries(gui_preview PRIVATE gui_widgets)
