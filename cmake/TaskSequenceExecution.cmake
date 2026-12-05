# sa-feature
# CTaskSequences and CTaskComplexUseSequence (0x6354D0): docs/notes/task_sequence_execution.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/TaskSequenceExecution.cpp)
add_executable(task_sequence_execution_comparison tests/task_sequence_execution_comparison.cpp)
target_link_libraries(task_sequence_execution_comparison PRIVATE SaGameCore)
set(SA_TASK_SEQUENCE_EXECUTION_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the task sequence execution comparison")
if(SA_TASK_SEQUENCE_EXECUTION_EXE)
    set(task_sequence_execution_fixture "${CMAKE_CURRENT_BINARY_DIR}/task_sequence_execution_oracle/fixture.txt")
    sa_add_oracle(task_sequence_execution SCRIPT tools/prepare_task_sequence_execution_oracle.py OUTPUT "${task_sequence_execution_fixture}"
        ARGS "${SA_TASK_SEQUENCE_EXECUTION_EXE}" "${task_sequence_execution_fixture}"
        DEPENDS "${SA_TASK_SEQUENCE_EXECUTION_EXE}" FOR task_sequence_execution_comparison)
    add_test(NAME task_sequence_execution_executable_comparison COMMAND task_sequence_execution_comparison "${task_sequence_execution_fixture}")
else()
    add_test(NAME task_sequence_execution_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_TASK_SEQUENCE_EXECUTION_EXE is empty")
    set_tests_properties(task_sequence_execution_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
