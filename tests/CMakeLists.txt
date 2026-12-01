function(program_test group name)
    set(expected "")
    if(ARGC GREATER 2)
        set(expected "${ARGV2}")
    endif()
    add_test(
        NAME "${group}.${name}"
        COMMAND "${CMAKE_COMMAND}"
            "-DMINILANG=$<TARGET_FILE:minilang>"
            "-DCASE=${CMAKE_CURRENT_SOURCE_DIR}/${group}/${name}"
            "-DDEMO=${PROJECT_SOURCE_DIR}/examples"
            "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/${name}.tac"
            "-DEXPECTED_ERROR=${expected}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check.cmake"
    )
    set_tests_properties("${group}.${name}" PROPERTIES LABELS "${group}" TIMEOUT 10)
endfunction()

program_test(basic declarations)
program_test(basic assignment)
program_test(basic precedence)
program_test(basic associativity)
program_test(control if_true)
program_test(control if_false)
program_test(control while_zero)
program_test(control while_count)
program_test(semantic undeclared "semantic:1:7: undeclared identifier 'score'")
program_test(semantic wrong_move_type "semantic:6:9: cannot assign bool to int variable 'move2'")
program_test(semantic wrong_rows_type "semantic:3:8: cannot assign bool to int variable 'rows'")
program_test(integration energy_race)
program_test(integration short_circuit)
program_test(integration drone_harvest)
program_test(integration drone_harvest_win)
program_test(limits nesting_at_limit)
program_test(limits chain_at_limit)
program_test(limits deep_blocks "syntax:1:257: nesting exceeds 256 levels")
program_test(limits deep_parentheses "syntax:1:263: nesting exceeds 256 levels")
program_test(limits deep_unary "syntax:1:263: nesting exceeds 256 levels")
program_test(limits long_chain "syntax:1:520: expression exceeds 256 levels")
program_test(limits nested_chains "syntax:1:721: expression exceeds 256 levels")

function(drone_test name source pattern)
    add_test(NAME "drone.${name}" COMMAND minilang_drone "${source}" --final)
    set_tests_properties("drone.${name}" PROPERTIES
        LABELS drone TIMEOUT 10 PASS_REGULAR_EXPRESSION "${pattern}")
endfunction()

if(TARGET minilang_drone)
    drone_test(one_row "${PROJECT_SOURCE_DIR}/examples/drone_harvest.src"
        "Harvested 5/15   Battery 40/60\nYOU LOSE: the program ended")
    drone_test(three_rows "${CMAKE_CURRENT_SOURCE_DIR}/integration/drone_harvest_win.src"
        "Harvested 15/15   Battery 0/60\nYOU WIN")
    drone_test(unknown_order "${CMAKE_CURRENT_SOURCE_DIR}/drone/unknown_order.src"
        "^unknown order: 9 ")
    drone_test(empty_battery "${CMAKE_CURRENT_SOURCE_DIR}/drone/empty_battery.src"
        "Battery 0/60\nYOU LOSE: battery empty")
endif()
