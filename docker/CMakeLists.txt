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
cmake_path(GET CMAKE_CURRENT_SOURCE_DIR PARENT_PATH PROJECT_ROOT)
set(M360_BIN_DIR "${PROJECT_ROOT}/bin" CACHE PATH "Component and executable output directory")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${M360_BIN_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${M360_BIN_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${M360_BIN_DIR}")

option(M360_SANITIZERS "Enable AddressSanitizer, leak detection where supported, and UBSan" OFF)
if(M360_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$" OR MSVC OR WIN32)
        message(FATAL_ERROR "M360_SANITIZERS requires GCC or Clang on a supported Unix platform")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=undefined
                        -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()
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
        add_executable(unit_tests
            "${PROJECT_ROOT}/test/unit/test_app_config.cpp"
            "${PROJECT_ROOT}/test/unit/test_HandleBody.cpp"
            "${PROJECT_ROOT}/test/unit/test_ServiceItems.cpp"
            "${PROJECT_ROOT}/test/unit/test_User.cpp"
            "${PROJECT_ROOT}/test/unit/test_Vehicle.cpp"
            "${PROJECT_ROOT}/test/unit/test_NecessaryPart.cpp"
            "${PROJECT_ROOT}/test/unit/test_Budget.cpp"
            "${PROJECT_ROOT}/test/unit/test_StatusHistory.cpp"
            "${PROJECT_ROOT}/test/unit/test_ServiceOrder.cpp"
            "${PROJECT_ROOT}/test/unit/test_FakeRepository.cpp"
            "${PROJECT_ROOT}/test/unit/test_OpeningData.cpp"
            "${PROJECT_ROOT}/test/unit/test_DomainEnums.cpp"
            "${PROJECT_ROOT}/test/unit/test_ServiceOrderService.cpp"
            "${PROJECT_ROOT}/test/unit/test_globals.cpp"
            "${PROJECT_ROOT}/test/integration/test_service_construction.cpp"
            "${PROJECT_ROOT}/src/dataAccess/FakeRepository.cpp")
        target_compile_definitions(unit_tests PRIVATE M360_BUSINESS_ONLY)
        target_include_directories(unit_tests PRIVATE "${PROJECT_ROOT}/src/dataAccess")
        target_link_libraries(unit_tests PRIVATE logicaNegocio Threads::Threads Catch2::Catch2WithMain)
        catch_discover_tests(unit_tests TEST_PREFIX "[unit] " PROPERTIES LABELS unit)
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
    add_library(gui_widgets OBJECT ${GUI_SOURCES} ${GUI_HEADERS} "${M360_GUI_SOURCE_ROOT}/src/gui/resources.qrc")
    configure_component(gui_widgets)
    target_include_directories(gui_widgets PUBLIC "${M360_GUI_SOURCE_ROOT}/include")
    set_target_properties(gui_widgets PROPERTIES
        AUTOMOC ON AUTORCC ON AUTOUIC ON POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(gui_widgets PUBLIC Qt6::Widgets logicaNegocio)

    add_library(gui SHARED "${PROJECT_ROOT}/src/presentation/QtViewFactory.cpp")
    configure_component(gui)
    target_link_libraries(gui PUBLIC logicaNegocio PRIVATE gui_widgets)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        set(gui_exports "${CMAKE_CURRENT_SOURCE_DIR}/gui.exports")
        target_link_options(gui PRIVATE "LINKER:--version-script=${gui_exports}")
        set_property(TARGET gui APPEND PROPERTY LINK_DEPENDS "${gui_exports}")
    endif()
    add_dependencies(components gui)
endif()

foreach(console_target IN ITEMS app app_conventional)
    add_executable(${console_target} "${PROJECT_ROOT}/src/presentation/ConsoleMain.cpp"
                                     "${PROJECT_ROOT}/src/presentation/Console.cpp")
    target_link_libraries(${console_target} PRIVATE dataAccess logicaNegocio)
endforeach()

if(TARGET gui)
    add_executable(app_gui "${PROJECT_ROOT}/src/main.cpp")
    target_link_libraries(app_gui PRIVATE gui dataAccess logicaNegocio Qt6::Widgets)
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(Catch2 3 REQUIRED)
    include(Catch)

    function(add_test_suite target_name suite_name)
        if(ARGN)
            set(SUITE_SOURCES ${ARGN})
        else()
            file(GLOB_RECURSE SUITE_SOURCES CONFIGURE_DEPENDS
                "${PROJECT_ROOT}/test/${suite_name}/*.cpp")
            list(FILTER SUITE_SOURCES EXCLUDE REGEX "/test_(permissions|order_journeys|policy|gui_persistence)[.]cpp$")
        endif()
        if(NOT TARGET gui)
            list(FILTER SUITE_SOURCES EXCLUDE REGEX "/gui_widgets/|test_gui_.*\\.cpp$")
        endif()
        list(FILTER SUITE_SOURCES EXCLUDE REGEX "/gui_ioc/|/test_public_api[.]cpp$")
        add_executable(${target_name} ${SUITE_SOURCES})
        target_link_libraries(${target_name} PRIVATE logicaNegocio Catch2::Catch2WithMain)
        file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/${suite_name}")
        if(target_name STREQUAL "acceptance_api_tests")
            set(suite_timeout TIMEOUT 25)
        endif()
        catch_discover_tests(${target_name}
            TEST_PREFIX "[${target_name}] "
            REPORTER JUnit
            OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/${suite_name}"
            OUTPUT_SUFFIX .xml
            PROPERTIES LABELS "${suite_name}" ${suite_timeout}
                ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                ENVIRONMENT_MODIFICATION "LC_NUMERIC=set:C")
    endfunction()

    add_test_suite(unit_tests unit)
    add_test_suite(funcional_tests funcional)
    add_test_suite(integration_tests integration)

    # As jornadas e permissões continuam obrigatórias nas branches de entrega.
    add_test_suite(policy_tests unit "${PROJECT_ROOT}/test/unit/test_policy.cpp")
    add_test_suite(workflow_tests funcional
        "${PROJECT_ROOT}/test/funcional/test_permissions.cpp"
        "${PROJECT_ROOT}/test/funcional/test_order_journeys.cpp")
    target_link_libraries(workflow_tests PRIVATE dataAccess)
    add_dependencies(unit_tests policy_tests)
    add_dependencies(funcional_tests workflow_tests)
    add_executable(public_api_tests "${PROJECT_ROOT}/test/integration/test_public_api.cpp")
    target_link_libraries(public_api_tests PRIVATE dataAccess logicaNegocio Catch2::Catch2WithMain)
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/reports/integration")
    catch_discover_tests(public_api_tests TEST_PREFIX "[integration_tests]"
        REPORTER JUnit OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/integration" OUTPUT_SUFFIX .xml
        PROPERTIES LABELS integration)
    add_dependencies(integration_tests public_api_tests)
    target_include_directories(integration_tests PRIVATE "${PROJECT_ROOT}/src/dataAccess")
    target_link_libraries(integration_tests PRIVATE dataAccess data_implementations SQLite::SQLite3 Threads::Threads)
    target_link_libraries(funcional_tests PRIVATE dataAccess)
    target_include_directories(unit_tests PRIVATE "${PROJECT_ROOT}/src/dataAccess"
                                                 "${PROJECT_ROOT}/src/logicaNegocio")
    target_link_libraries(unit_tests PRIVATE data_implementations SQLite::SQLite3 Threads::Threads)

    if(TARGET gui)
        find_package(Qt6 REQUIRED COMPONENTS Test)
        target_link_libraries(unit_tests PRIVATE gui_widgets Qt6::Widgets Qt6::Test)
        target_link_libraries(integration_tests PRIVATE gui gui_widgets Qt6::Widgets Qt6::Test)
        add_test_suite(acceptance_tests acceptance)
        target_link_libraries(acceptance_tests PRIVATE dataAccess gui_widgets Qt6::Widgets Qt6::Test)
        # As jornadas pela IoC só enxergam as bibliotecas públicas.
        add_test_suite(acceptance_api_tests acceptance
            "${PROJECT_ROOT}/test/acceptance/test_gui_persistence.cpp")
        target_link_libraries(acceptance_api_tests PRIVATE gui dataAccess Qt6::Widgets Qt6::Test)
        add_dependencies(acceptance_tests acceptance_api_tests)
        foreach(test_target IN ITEMS unit_tests integration_tests acceptance_tests acceptance_api_tests)
            target_sources(${test_target} PRIVATE "${PROJECT_ROOT}/test/GuiTestLifecycle.cpp")
        endforeach()

        add_executable(gui_api_tests
            "${PROJECT_ROOT}/test/integration/gui_ioc/test_gui_ioc.cpp"
            "${PROJECT_ROOT}/test/integration/gui_ioc/test_gui_backends.cpp"
            "${PROJECT_ROOT}/test/GuiTestLifecycle.cpp")
        target_link_libraries(gui_api_tests PRIVATE gui dataAccess Qt6::Widgets Qt6::Test
                                                   Catch2::Catch2WithMain)
        catch_discover_tests(gui_api_tests TEST_PREFIX "[integration_tests]"
            REPORTER JUnit OUTPUT_DIR "${CMAKE_BINARY_DIR}/reports/integration" OUTPUT_SUFFIX .xml
            PROPERTIES LABELS integration TIMEOUT 25 ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
                ENVIRONMENT_MODIFICATION "LC_NUMERIC=set:C")
        add_dependencies(integration_tests app_gui gui_api_tests)
        add_test(NAME "[gui] SQLite após reinício da GUI" COMMAND "${CMAKE_COMMAND}"
            "-DTEST_APP=$<TARGET_FILE:acceptance_api_tests>"
            -P "${PROJECT_ROOT}/test/acceptance/test_gui_restart.cmake")
        set_tests_properties("[gui] SQLite após reinício da GUI" PROPERTIES LABELS acceptance
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;LC_NUMERIC=C" TIMEOUT 45)
        add_test(NAME "[gui] app grafico" COMMAND "${CMAKE_COMMAND}"
            "-DAPP=$<TARGET_FILE:app_gui>" -P "${PROJECT_ROOT}/test/integration/test_app_gui.cmake")
        set_tests_properties("[gui] app grafico" PROPERTIES LABELS integration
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
            -P "${PROJECT_ROOT}/test/integration/check_exports.cmake")
        set_tests_properties("[integration] símbolos públicos" PROPERTIES LABELS integration)
    endif()

    add_dependencies(integration_tests app app_conventional)
    add_test(NAME "[integration] app convencional" COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:app_conventional>" -P "${PROJECT_ROOT}/test/integration/test_app.cmake")
    set_tests_properties("[integration] app convencional" PROPERTIES LABELS integration)
    add_test(NAME "[integration] CLI compatível da develop" COMMAND "${CMAKE_COMMAND}"
        "-DAPP=$<TARGET_FILE:app>" -P "${PROJECT_ROOT}/test/integration/test_app.cmake")
    set_tests_properties("[integration] CLI compatível da develop" PROPERTIES LABELS integration)
endif()
