cmake_minimum_required(VERSION 3.25)
project(MeuProjeto LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH PROJECT_ROOT)
find_package(Threads REQUIRED)

function(configure_component target)
    target_include_directories(${target} PUBLIC "${PROJECT_ROOT}/include")
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endfunction()

file(GLOB BUSINESS_SOURCES CONFIGURE_DEPENDS "${PROJECT_ROOT}/src/logicaNegocio/*.cpp")
add_library(logicaNegocio SHARED ${BUSINESS_SOURCES})
configure_component(logicaNegocio)
set_target_properties(logicaNegocio PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
target_link_libraries(logicaNegocio PRIVATE Threads::Threads)

option(M360_BUSINESS_ONLY "Build and test the business module without SQLite or Qt" OFF)
if(M360_BUSINESS_ONLY)
    include(CTest)
    if(BUILD_TESTING)
        find_package(Catch2 3 REQUIRED)
        include(Catch)
        add_executable(tests_business
            "${PROJECT_ROOT}/tests/unit/test_app_config.cpp"
            "${PROJECT_ROOT}/tests/unit/test_service_order.cpp"
            "${PROJECT_ROOT}/tests/unit/test_value_classes.cpp"
            "${PROJECT_ROOT}/tests/integration/test_service_construction.cpp"
            "${PROJECT_ROOT}/src/dataAccess/FakeRepository.cpp")
        target_compile_definitions(tests_business PRIVATE dataAccess_EXPORTS)
        target_link_libraries(tests_business PRIVATE logicaNegocio Threads::Threads Catch2::Catch2WithMain)
        catch_discover_tests(tests_business)
    endif()
    return()
endif()

find_package(SQLite3 3.37 REQUIRED)
file(GLOB DATA_SOURCES CONFIGURE_DEPENDS "${PROJECT_ROOT}/src/dataAccess/*.cpp")
add_library(dataAccess SHARED ${DATA_SOURCES})
configure_component(dataAccess)
set_target_properties(dataAccess PROPERTIES CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
# Persistência reutiliza os tipos de valor e a OS existentes do domínio.
target_link_libraries(dataAccess PUBLIC logicaNegocio PRIVATE SQLite::SQLite3 Threads::Threads)

add_custom_target(components DEPENDS dataAccess logicaNegocio)

set(M360_GUI_SOURCE_ROOT "${PROJECT_ROOT}" CACHE PATH "Tree containing the official Qt GUI")
file(GLOB GUI_SOURCES CONFIGURE_DEPENDS "${M360_GUI_SOURCE_ROOT}/src/gui/*.cpp")
if(GUI_SOURCES)
    file(GLOB GUI_HEADERS CONFIGURE_DEPENDS "${M360_GUI_SOURCE_ROOT}/include/gui/*.h"
                                             "${M360_GUI_SOURCE_ROOT}/src/gui/*.h")
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
    add_library(gui SHARED ${GUI_SOURCES} ${GUI_HEADERS}
        "${PROJECT_ROOT}/src/presentation/QtViewFactory.cpp")
    configure_component(gui)
    target_include_directories(gui PUBLIC "${M360_GUI_SOURCE_ROOT}/include")
    set_target_properties(gui PROPERTIES AUTOMOC ON AUTORCC ON AUTOUIC ON
                                         WINDOWS_EXPORT_ALL_SYMBOLS ON)
    target_link_libraries(gui PUBLIC Qt6::Widgets logicaNegocio)
    add_dependencies(components gui)
endif()

add_executable(app "${PROJECT_ROOT}/src/main.cpp" "${PROJECT_ROOT}/src/presentation/Console.cpp")
target_link_libraries(app PRIVATE dataAccess logicaNegocio)

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 3 REQUIRED)
    include(Catch)

    function(add_test_suite suite_name)
        file(GLOB_RECURSE SUITE_SOURCES CONFIGURE_DEPENDS
            "${PROJECT_ROOT}/tests/${suite_name}/*.cpp")
        add_executable(tests_${suite_name} ${SUITE_SOURCES})
        target_link_libraries(tests_${suite_name} PRIVATE dataAccess logicaNegocio
                                                       Catch2::Catch2WithMain)
        if(TARGET gui)
            target_link_libraries(tests_${suite_name} PRIVATE gui)
        endif()
        catch_discover_tests(tests_${suite_name}
            TEST_PREFIX "[${suite_name}] "
            PROPERTIES LABELS "${suite_name}" ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endfunction()

    add_test_suite(unit)
    add_test_suite(func)
    add_test_suite(integration)
    target_link_libraries(tests_integration PRIVATE Threads::Threads)
    if(TARGET gui)
        add_executable(tests_gui_ioc "${PROJECT_ROOT}/tests/gui_ioc/test_gui_ioc.cpp")
        target_link_libraries(tests_gui_ioc PRIVATE gui dataAccess Catch2::Catch2WithMain)
        catch_discover_tests(tests_gui_ioc PROPERTIES LABELS "gui;integration"
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    endif()
    target_link_libraries(tests_unit PRIVATE SQLite::SQLite3)
    add_dependencies(tests_integration app)
    add_test(NAME "[integration] app convencional" COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:app>" -P "${PROJECT_ROOT}/tests/integration/test_app.cmake")
    set_tests_properties("[integration] app convencional" PROPERTIES LABELS integration)
endif()
