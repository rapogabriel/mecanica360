# Verifica o executável gráfico app_gui em modo --smoke (plataforma Qt offscreen).
string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef suffix)
set(temp "${CMAKE_CURRENT_BINARY_DIR}/m360-app-gui-${suffix}")
file(MAKE_DIRECTORY "${temp}")

function(invoke result output)
    execute_process(COMMAND "${APP}" ${ARGN} WORKING_DIRECTORY "${temp}"
        RESULT_VARIABLE status OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr
        TIMEOUT 20)
    set(${result} "${status}" PARENT_SCOPE)
    set(${output} "${stdout}${stderr}" PARENT_SCOPE)
endfunction()

function(require_result good actual details)
    if(NOT "${good}" STREQUAL "${actual}")
        file(REMOVE_RECURSE "${temp}")
        message(FATAL_ERROR "Esperado ${good}, obtido ${actual}. ${details}")
    endif()
endfunction()

function(require_file path details)
    if(NOT EXISTS "${path}")
        file(REMOVE_RECURSE "${temp}")
        message(FATAL_ERROR "Arquivo esperado ausente: ${path}. ${details}")
    endif()
endfunction()

# Opção desconhecida e opção sem valor: erro de uso (2), sem abrir a GUI.
invoke(status output --invalid)
require_result(2 "${status}" "${output}")
invoke(status output --sqlite)
require_result(2 "${status}" "${output}")

# --help não abre a GUI.
invoke(status output --help)
require_result(0 "${status}" "${output}")

# SQLite: a primeira execução cria o banco; a segunda reabre o mesmo arquivo.
set(database "${temp}/oficina.db")
invoke(status output --smoke --sqlite "${database}" --company "Oficina Teste" --brand "Marca Teste")
require_result(0 "${status}" "${output}")
require_file("${database}" "${output}")
invoke(status output --smoke --sqlite "${database}" --company "Outra Oficina" --brand "Outra Marca")
require_result(0 "${status}" "${output}")

# Memória: nada é gravado em disco, nem o banco padrão.
invoke(status output --smoke --memory)
require_result(0 "${status}" "${output}")
if(EXISTS "${temp}/mecanica360.db")
    file(REMOVE_RECURSE "${temp}")
    message(FATAL_ERROR "O modo memória criou o banco padrão.")
endif()

# Configuração inválida (nome da empresa vazio) é rejeitada pelo framework.
invoke(status output --smoke --memory --company "")
require_result(2 "${status}" "${output}")

file(REMOVE_RECURSE "${temp}")
