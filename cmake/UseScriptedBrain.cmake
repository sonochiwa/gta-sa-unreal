# sa-feature
# Use scripted brain task (0x6358B0): docs/notes/use_scripted_brain.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/UseScriptedBrain.cpp)
add_executable(use_scripted_brain_comparison tests/use_scripted_brain_comparison.cpp)
target_link_libraries(use_scripted_brain_comparison PRIVATE SaGameCore)
set(SA_USE_SCRIPTED_BRAIN_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the use scripted brain comparison")
if(SA_USE_SCRIPTED_BRAIN_EXE)
    set(use_scripted_brain_fixture "${CMAKE_CURRENT_BINARY_DIR}/use_scripted_brain_oracle/fixture.txt")
    sa_add_oracle(use_scripted_brain SCRIPT tools/prepare_use_scripted_brain_oracle.py OUTPUT "${use_scripted_brain_fixture}"
        ARGS "${SA_USE_SCRIPTED_BRAIN_EXE}" "${use_scripted_brain_fixture}"
        DEPENDS "${SA_USE_SCRIPTED_BRAIN_EXE}" FOR use_scripted_brain_comparison)
    add_test(NAME use_scripted_brain_executable_comparison COMMAND use_scripted_brain_comparison "${use_scripted_brain_fixture}")
else()
    add_test(NAME use_scripted_brain_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_USE_SCRIPTED_BRAIN_EXE is empty")
    set_tests_properties(use_scripted_brain_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
