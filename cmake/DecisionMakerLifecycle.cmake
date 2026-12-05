# sa-feature
# Decision maker lifecycle (0x600530): docs/notes/decision_maker_lifecycle.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/DecisionMakerLifecycle.cpp)
add_executable(decision_maker_lifecycle_comparison tests/decision_maker_lifecycle_comparison.cpp)
target_link_libraries(decision_maker_lifecycle_comparison PRIVATE SaGameCore)
set(SA_DECISION_MAKER_LIFECYCLE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the decision maker lifecycle comparison")
if(SA_DECISION_MAKER_LIFECYCLE_EXE)
    set(decision_maker_lifecycle_fixture "${CMAKE_CURRENT_BINARY_DIR}/decision_maker_lifecycle_oracle/fixture.txt")
    sa_add_oracle(decision_maker_lifecycle SCRIPT tools/prepare_decision_maker_lifecycle_oracle.py OUTPUT "${decision_maker_lifecycle_fixture}"
        ARGS "${SA_DECISION_MAKER_LIFECYCLE_EXE}" "${decision_maker_lifecycle_fixture}"
        DEPENDS "${SA_DECISION_MAKER_LIFECYCLE_EXE}" FOR decision_maker_lifecycle_comparison)
    add_test(NAME decision_maker_lifecycle_executable_comparison COMMAND decision_maker_lifecycle_comparison "${decision_maker_lifecycle_fixture}")
else()
    add_test(NAME decision_maker_lifecycle_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_DECISION_MAKER_LIFECYCLE_EXE is empty")
    set_tests_properties(decision_maker_lifecycle_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
