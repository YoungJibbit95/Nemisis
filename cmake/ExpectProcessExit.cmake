foreach(required_variable IN ITEMS PROGRAM ARGUMENT EXPECTED_EXIT_CODE)
    if(NOT DEFINED ${required_variable} OR "${${required_variable}}" STREQUAL "")
        message(FATAL_ERROR "${required_variable} is required")
    endif()
endforeach()

execute_process(
    COMMAND "${PROGRAM}" "${ARGUMENT}"
    RESULT_VARIABLE actual_exit_code
    OUTPUT_VARIABLE process_stdout
    ERROR_VARIABLE process_stderr
)

if(NOT "${actual_exit_code}" STREQUAL "${EXPECTED_EXIT_CODE}")
    message(FATAL_ERROR
        "Expected '${PROGRAM} ${ARGUMENT}' to exit ${EXPECTED_EXIT_CODE}, but got "
        "'${actual_exit_code}'.\nstdout:\n${process_stdout}\nstderr:\n${process_stderr}"
    )
endif()

message(STATUS
    "Observed expected exit code ${EXPECTED_EXIT_CODE} from '${PROGRAM} ${ARGUMENT}'"
)
