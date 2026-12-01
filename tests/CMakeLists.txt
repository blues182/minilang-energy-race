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
program_test(integration energy_race)
program_test(integration short_circuit)
program_test(limits nesting_at_limit)
program_test(limits chain_at_limit)
program_test(limits deep_blocks "syntax:1:257: nesting exceeds 256 levels")
program_test(limits deep_parentheses "syntax:1:263: nesting exceeds 256 levels")
program_test(limits deep_unary "syntax:1:263: nesting exceeds 256 levels")
program_test(limits long_chain "syntax:1:520: expression exceeds 256 levels")
program_test(limits nested_chains "syntax:1:721: expression exceeds 256 levels")

function(drone_test name pattern)
    add_test(NAME "drone.${name}"
        COMMAND minilang_drone "${PROJECT_SOURCE_DIR}/examples/${name}.src" --final)
    set_tests_properties("drone.${name}" PROPERTIES
        LABELS drone TIMEOUT 10 PASS_REGULAR_EXPRESSION "${pattern}")
endfunction()

if(TARGET minilang_drone)
    drone_test(dron_inicio "Cosecha 5/15   Bateria 40/60\nPERDISTE: el programa termino")
    drone_test(dron_gana "Cosecha 15/15   Bateria 0/60\nGANASTE")
endif()
