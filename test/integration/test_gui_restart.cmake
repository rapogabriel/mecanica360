# Executa os dois estágios da jornada em processos separados, sobre o mesmo arquivo.
string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef suffix)
set(temp "${CMAKE_CURRENT_BINARY_DIR}/m360-restart-${suffix}")
file(MAKE_DIRECTORY "${temp}")
set(ENV{M360_GUI_RESTART_DB} "${temp}/orders.db")

foreach(stage IN ITEMS write read)
    execute_process(COMMAND "${TEST_APP}" "[restart-${stage}]"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE errors TIMEOUT 20)
    message(STATUS "${stage}: ${output}${errors}")
    if(NOT "${status}" STREQUAL "0" OR NOT EXISTS "$ENV{M360_GUI_RESTART_DB}")
        file(REMOVE_RECURSE "${temp}")
        message(FATAL_ERROR "Falha no estágio ${stage} com resultado ${status}")
    endif()
endforeach()

file(REMOVE_RECURSE "${temp}")
