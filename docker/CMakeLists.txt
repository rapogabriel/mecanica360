cmake_minimum_required(VERSION 3.25)
project(MeuProjeto LANGUAGES CXX)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH PROJECT_ROOT)
find_package(Threads REQUIRED)

function(configure_component target)
    target_include_directories(${target} PUBLIC "${PROJECT_ROOT}/include")
    set_target_properties(${target} PROPERTIES
        CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
endfunction()

file(GLOB BUSINESS_SOURCES CONFIGURE_DEPENDS "${PROJECT_ROOT}/src/logicaNegocio/*.cpp")
add_library(logicaNegocio SHARED ${BUSINESS_SOURCES})
configure_component(logicaNegocio)
target_link_libraries(logicaNegocio PRIVATE Threads::Threads)

option(M360_BUSINESS_ONLY "Build and test the business module without SQLite or Qt" OFF)
set(M360_SERVICE_POLICY "default" CACHE STRING "Compile-time service policy: default or example")
set_property(CACHE M360_SERVICE_POLICY PROPERTY STRINGS default example)
if(NOT M360_SERVICE_POLICY STREQUAL "default" AND NOT M360_SERVICE_POLICY STREQUAL "example")
    message(FATAL_ERROR "M360_SERVICE_POLICY must be 'default' or 'example'")
endif()
if(M360_SERVICE_POLICY STREQUAL "example")
    target_compile_definitions(logicaNegocio PRIVATE M360_USE_EXAMPLE_POLICY)
endif()
if(M360_BUSINESS_ONLY)
    include(CTest)
    if(BUILD_TESTING)
        find_package(Catch2 3 REQUIRED)
        include(Catch)
        add_executable(tests_business
            "${PROJECT_ROOT}/tests/unit/test_app_config.cpp"
            "${PROJECT_ROOT}/tests/integration/test_service_construction.cpp"
            "${PROJECT_ROOT}/test/unit/test_User.cpp"
            "${PROJECT_ROOT}/test/unit/test_Vehicle.cpp"
            "${PROJECT_ROOT}/test/unit/test_NecessaryPart.cpp"
            "${PROJECT_ROOT}/test/unit/test_Budget.cpp"
            "${PROJECT_ROOT}/test/unit/test_StatusHistory.cpp"
            "${PROJECT_ROOT}/test/unit/test_ServiceOrder.cpp"
            "${PROJECT_ROOT}/test/unit/test_FakeRepository.cpp"
            "${PROJECT_ROOT}/test/unit/test_OpeningData.cpp"
            "${PROJECT_ROOT}/test/unit/test_DomainEnums.cpp"
            "${PROJECT_ROOT}/src/dataAccess/FakeRepository.cpp")
        target_compile_definitions(tests_business PRIVATE M360_BUSINESS_ONLY)
        target_include_directories(tests_business PRIVATE "${PROJECT_ROOT}/src/dataAccess")
        target_link_libraries(tests_business PRIVATE logicaNegocio Threads::Threads Catch2::Catch2WithMain)
        catch_discover_tests(tests_business)
    endif()
    return()
endif()

find_package(SQLite3 3.37 REQUIRED)
add_library(data_implementations OBJECT
    "${PROJECT_ROOT}/src/dataAccess/FakeRepository.cpp"
    "${PROJECT_ROOT}/src/dataAccess/SqliteRepository.cpp")
configure_component(data_implementations)
set_target_properties(data_implementations PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(data_implementations PRIVATE logicaNegocio SQLite::SQLite3 Threads::Threads)

add_library(dataAccess SHARED "${PROJECT_ROOT}/src/dataAccess/RepositoryFactory.cpp")
configure_component(dataAccess)
target_link_libraries(dataAccess PUBLIC logicaNegocio PRIVATE data_implementations)

add_custom_target(components DEPENDS dataAccess logicaNegocio)

set(M360_GUI_SOURCE_ROOT "${PROJECT_ROOT}" CACHE PATH "Tree containing the official Qt GUI")
file(GLOB GUI_SOURCES CONFIGURE_DEPENDS "${M360_GUI_SOURCE_ROOT}/src/gui/*.cpp")
if(GUI_SOURCES)
    file(GLOB GUI_HEADERS CONFIGURE_DEPENDS "${M360_GUI_SOURCE_ROOT}/include/gui/*.h"
                                             "${M360_GUI_SOURCE_ROOT}/src/gui/*.h")
    find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
    add_library(gui_widgets STATIC ${GUI_SOURCES} ${GUI_HEADERS} "${M360_GUI_SOURCE_ROOT}/src/gui/resources.qrc")
    configure_component(gui_widgets)
    target_include_directories(gui_widgets PUBLIC "${M360_GUI_SOURCE_ROOT}/include")
    set_target_properties(gui_widgets PROPERTIES
        AUTOMOC ON AUTORCC ON AUTOUIC ON POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(gui_widgets PUBLIC Qt6::Widgets logicaNegocio)

    add_library(gui SHARED "${PROJECT_ROOT}/src/presentation/QtViewFactory.cpp")
    configure_component(gui)
    target_link_libraries(gui PUBLIC logicaNegocio PRIVATE gui_widgets)
    add_dependencies(components gui)
endif()

add_executable(app "${PROJECT_ROOT}/src/main.cpp" "${PROJECT_ROOT}/src/presentation/Console.cpp")
target_link_libraries(app PRIVATE dataAccess logicaNegocio)

# Cliente gráfico (issue #85): usa só cabeçalhos públicos e as bibliotecas dinâmicas.
# O executável console `app` acima permanece inalterado.
if(TARGET gui)
    add_executable(app_gui "${PROJECT_ROOT}/src/gui_client/main.cpp")
    target_link_libraries(app_gui PRIVATE gui dataAccess logicaNegocio Qt6::Widgets)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 3 REQUIRED)
    include(Catch)

    function(add_test_suite suite_name)
        file(GLOB_RECURSE SUITE_SOURCES CONFIGURE_DEPENDS
            "${PROJECT_ROOT}/tests/${suite_name}/*.cpp")
        if(suite_name STREQUAL "unit")
            file(GLOB_RECURSE DOMAIN_UNIT_SOURCES CONFIGURE_DEPENDS
                "${PROJECT_ROOT}/test/unit/*.cpp")
            list(APPEND SUITE_SOURCES ${DOMAIN_UNIT_SOURCES})
        endif()
        if(NOT TARGET gui)
            list(FILTER SUITE_SOURCES EXCLUDE REGEX "test_gui_.*\\.cpp$")
        endif()
        list(REMOVE_ITEM SUITE_SOURCES "${PROJECT_ROOT}/tests/integration/test_public_api.cpp")
        add_executable(tests_${suite_name} ${SUITE_SOURCES})
        target_link_libraries(tests_${suite_name} PRIVATE logicaNegocio Catch2::Catch2WithMain)
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/${suite_name}")
        catch_discover_tests(tests_${suite_name}
            TEST_PREFIX "[${suite_name}] "
            REPORTER JUnit
            OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/${suite_name}"
            OUTPUT_SUFFIX .xml
            PROPERTIES LABELS "${suite_name}" ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_NUMERIC=C")
    endfunction()

    add_test_suite(unit)
    add_test_suite(func)
    add_test_suite(integration)
    add_executable(tests_public_api "${PROJECT_ROOT}/tests/integration/test_public_api.cpp")
    target_link_libraries(tests_public_api PRIVATE dataAccess logicaNegocio Catch2::Catch2WithMain)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/integration")
    catch_discover_tests(tests_public_api TEST_PREFIX "[api] " REPORTER JUnit
        OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/integration" OUTPUT_SUFFIX .xml
        PROPERTIES LABELS integration)
    add_dependencies(tests_integration tests_public_api)
    target_include_directories(tests_integration PRIVATE "${PROJECT_ROOT}/src/dataAccess")
    target_link_libraries(tests_integration PRIVATE dataAccess data_implementations SQLite::SQLite3 Threads::Threads)
    target_link_libraries(tests_func PRIVATE dataAccess)
    target_include_directories(tests_unit PRIVATE "${PROJECT_ROOT}/src/dataAccess"
                                                 "${PROJECT_ROOT}/src/logicaNegocio")
    target_link_libraries(tests_unit PRIVATE data_implementations SQLite::SQLite3 Threads::Threads)

    if(TARGET gui)
        find_package(Qt6 REQUIRED COMPONENTS Test)
        target_link_libraries(tests_unit PRIVATE gui_widgets Qt6::Widgets Qt6::Test)
        target_link_libraries(tests_func PRIVATE gui_widgets Qt6::Widgets Qt6::Test)
        target_link_libraries(tests_integration PRIVATE gui_widgets Qt6::Widgets Qt6::Test)
        add_executable(tests_gui_ioc "${PROJECT_ROOT}/tests/gui_ioc/test_gui_ioc.cpp")
        target_link_libraries(tests_gui_ioc PRIVATE gui dataAccess Qt6::Widgets Qt6::Test
                                                 Catch2::Catch2WithMain)
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/gui_ioc")
        catch_discover_tests(tests_gui_ioc REPORTER JUnit
            OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/gui_ioc" OUTPUT_SUFFIX .xml
            PROPERTIES LABELS gui
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
        add_executable(tests_gui_persistence "${PROJECT_ROOT}/tests/gui_ioc/test_gui_persistence.cpp")
        target_link_libraries(tests_gui_persistence PRIVATE gui dataAccess Qt6::Widgets
                                                 Catch2::Catch2WithMain)
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/gui_persistence")
        catch_discover_tests(tests_gui_persistence REPORTER JUnit
            OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/gui_persistence" OUTPUT_SUFFIX .xml
            PROPERTIES LABELS gui
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
        add_dependencies(tests_integration tests_gui_persistence)
        add_dependencies(tests_integration tests_gui_ioc)
        add_dependencies(tests_integration app_gui)
        add_test(NAME "[gui] app grafico" COMMAND "${CMAKE_COMMAND}"
            "-DAPP=$<TARGET_FILE:app_gui>" -P "${PROJECT_ROOT}/tests/integration/test_app_gui.cmake")
        set_tests_properties("[gui] app grafico" PROPERTIES LABELS gui
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 120)
        set(gui_export_argument "-DGUI=$<TARGET_FILE:gui>")
    endif()

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_NM)
        if(CMAKE_OBJDUMP)
            set(dependency_check_argument "-DOBJDUMP=${CMAKE_OBJDUMP}")
        endif()
        add_test(NAME "[integration] símbolos públicos" COMMAND "${CMAKE_COMMAND}"
            "-DNM=${CMAKE_NM}"
            "-DDATA=$<TARGET_FILE:dataAccess>"
            "-DBUSINESS=$<TARGET_FILE:logicaNegocio>"
            ${gui_export_argument} ${dependency_check_argument}
            -P "${PROJECT_ROOT}/tests/integration/check_exports.cmake")
        set_tests_properties("[integration] símbolos públicos" PROPERTIES LABELS integration)
    endif()

    add_dependencies(tests_integration app)
    add_test(NAME "[integration] app convencional" COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:app>" -P "${PROJECT_ROOT}/tests/integration/test_app.cmake")
    set_tests_properties("[integration] app convencional" PROPERTIES LABELS integration)
endif()