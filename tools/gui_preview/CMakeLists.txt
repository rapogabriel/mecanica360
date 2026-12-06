# Executavel OPCIONAL para ver a GUI (nao faz parte do build do projeto nem dos testes).
#
#   cmake -S tools/gui_preview -B build-preview -G Ninja
#   cmake --build build-preview
#   ./build-preview/gui_preview --role mechanic
#
# Opcoes: --role mechanic|stockroom|customer|manager  --error  --shot arquivo.png
cmake_minimum_required(VERSION 3.25)
project(GuiPreview LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH TOOLS_DIR)
cmake_path(GET TOOLS_DIR PARENT_PATH PROJECT_ROOT)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

file(GLOB_RECURSE PREVIEW_SOURCES CONFIGURE_DEPENDS "${PROJECT_ROOT}/src/*.cpp")
list(REMOVE_ITEM PREVIEW_SOURCES
    "${PROJECT_ROOT}/src/main.cpp"
    "${PROJECT_ROOT}/src/FakeRepository.cpp")
file(GLOB_RECURSE PREVIEW_HEADERS CONFIGURE_DEPENDS "${PROJECT_ROOT}/include/gui/*.h")

add_executable(gui_preview main.cpp ${PREVIEW_SOURCES} ${PREVIEW_HEADERS})
target_include_directories(gui_preview PRIVATE "${PROJECT_ROOT}/include")
target_link_libraries(gui_preview PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
target_compile_options(gui_preview PRIVATE -Wall -Wextra -Wpedantic)
