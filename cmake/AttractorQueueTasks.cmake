# sa-feature
# Attractor queue task ownership (0x5EC500): docs/notes/attractor_queue_tasks.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/AttractorQueueTasks.cpp)
add_executable(attractor_queue_tasks_comparison tests/attractor_queue_tasks_comparison.cpp)
target_link_libraries(attractor_queue_tasks_comparison PRIVATE SaGameCore)
set(SA_ATTRACTOR_QUEUE_TASKS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the attractor queue tasks comparison")
if(SA_ATTRACTOR_QUEUE_TASKS_EXE)
    set(attractor_queue_tasks_fixture "${CMAKE_CURRENT_BINARY_DIR}/attractor_queue_tasks_oracle/fixture.txt")
    sa_add_oracle(attractor_queue_tasks SCRIPT tools/prepare_attractor_queue_tasks_oracle.py OUTPUT "${attractor_queue_tasks_fixture}"
        ARGS "${SA_ATTRACTOR_QUEUE_TASKS_EXE}" "${attractor_queue_tasks_fixture}"
        DEPENDS "${SA_ATTRACTOR_QUEUE_TASKS_EXE}" FOR attractor_queue_tasks_comparison)
    add_test(NAME attractor_queue_tasks_executable_comparison COMMAND attractor_queue_tasks_comparison "${attractor_queue_tasks_fixture}")
else()
    add_test(NAME attractor_queue_tasks_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_ATTRACTOR_QUEUE_TASKS_EXE is empty")
    set_tests_properties(attractor_queue_tasks_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
