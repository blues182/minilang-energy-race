get_filename_component(test_name "${CASE}" NAME)
set(source "${CASE}.src")
if(test_name STREQUAL "energy_race")
    set(source "${DEMO}/energy_race.src")
elseif(test_name STREQUAL "wrong_move_type")
    set(source "${DEMO}/energy_race_error.src")
elseif(test_name STREQUAL "drone_harvest")
    set(source "${DEMO}/drone_harvest.src")
elseif(test_name STREQUAL "wrong_rows_type")
    set(source "${DEMO}/drone_harvest_error.src")
endif()

file(REMOVE "${OUTPUT}")
execute_process(
    COMMAND "${MINILANG}" compile "${source}" -o "${OUTPUT}"
    RESULT_VARIABLE status OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr
)
if(NOT EXPECTED_ERROR STREQUAL "")
    if(NOT status EQUAL 1 OR NOT stderr STREQUAL "${EXPECTED_ERROR}\n"
       OR NOT stdout STREQUAL "" OR EXISTS "${OUTPUT}")
        message(FATAL_ERROR "Expected diagnostic '${EXPECTED_ERROR}', received status '${status}' and stderr '${stderr}'")
    endif()
    return()
endif()

if(NOT status EQUAL 0 OR NOT stderr STREQUAL "" OR NOT EXISTS "${OUTPUT}")
    message(FATAL_ERROR "Compilation failed (${status}): ${stderr}")
endif()

file(READ "${CASE}.tac" expected_tac)
file(READ "${OUTPUT}" actual_tac)
if(NOT actual_tac STREQUAL expected_tac)
    message(FATAL_ERROR "TAC differs from ${CASE}.tac\nActual:\n${actual_tac}")
endif()

execute_process(
    COMMAND "${MINILANG}" run "${OUTPUT}"
    RESULT_VARIABLE status OUTPUT_VARIABLE stdout ERROR_VARIABLE stderr
)
file(READ "${CASE}.out" expected_stdout)
if(NOT status EQUAL 0 OR NOT stderr STREQUAL "" OR NOT stdout STREQUAL expected_stdout)
    message(FATAL_ERROR "Runner status ${status}, stderr: ${stderr}\nExpected:\n${expected_stdout}\nActual:\n${stdout}")
endif()
