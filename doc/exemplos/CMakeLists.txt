cmake_minimum_required(VERSION 3.25)
project(ExemplosMecanica360 LANGUAGES CXX)

set(M360_ROOT "" CACHE PATH "Raiz do código Mecânica360")
set(M360_LIB_DIR "" CACHE PATH "Diretório das bibliotecas compartilhadas")
option(M360_EXAMPLE_QT "Compilar também o exemplo de cliente Qt" OFF)

find_library(M360_DATA NAMES dataAccess HINTS "${M360_LIB_DIR}" NO_DEFAULT_PATH REQUIRED)
find_library(M360_BUSINESS NAMES logicaNegocio HINTS "${M360_LIB_DIR}" NO_DEFAULT_PATH REQUIRED)

add_executable(m360_cliente cliente.cpp)
target_compile_features(m360_cliente PRIVATE cxx_std_23)
target_include_directories(m360_cliente PRIVATE "${M360_ROOT}/include")
target_link_libraries(m360_cliente PRIVATE "${M360_DATA}" "${M360_BUSINESS}")

if(M360_EXAMPLE_QT)
    find_package(Qt6 REQUIRED COMPONENTS Widgets)
    find_library(M360_GUI NAMES gui HINTS "${M360_LIB_DIR}" NO_DEFAULT_PATH REQUIRED)
    add_executable(m360_cliente_qt cliente_qt.cpp)
    target_compile_features(m360_cliente_qt PRIVATE cxx_std_23)
    target_include_directories(m360_cliente_qt PRIVATE "${M360_ROOT}/include")
    target_link_libraries(m360_cliente_qt PRIVATE
        "${M360_GUI}" "${M360_DATA}" "${M360_BUSINESS}" Qt6::Widgets)
endif()
