# sa-feature
# CTaskComplexUseEffect (0x6321F0): docs/notes/use_effect_task.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/UseEffectTask.cpp)
add_executable(use_effect_task_comparison tests/use_effect_task_comparison.cpp)
target_link_libraries(use_effect_task_comparison PRIVATE SaGameCore)
set(SA_USE_EFFECT_TASK_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the use effect task comparison")
if(SA_USE_EFFECT_TASK_EXE)
    set(use_effect_task_fixture "${CMAKE_CURRENT_BINARY_DIR}/use_effect_task_oracle/fixture.txt")
    sa_add_oracle(use_effect_task SCRIPT tools/prepare_use_effect_task_oracle.py OUTPUT "${use_effect_task_fixture}"
        ARGS "${SA_USE_EFFECT_TASK_EXE}" "${use_effect_task_fixture}"
        DEPENDS "${SA_USE_EFFECT_TASK_EXE}" FOR use_effect_task_comparison)
    add_test(NAME use_effect_task_executable_comparison COMMAND use_effect_task_comparison "${use_effect_task_fixture}")
else()
    add_test(NAME use_effect_task_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_USE_EFFECT_TASK_EXE is empty")
    set_tests_properties(use_effect_task_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
