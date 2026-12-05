# sa-feature
# Script runtime extras (0x470480): docs/notes/script_runtime_extras.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/ScriptRuntimeExtras.cpp)
add_executable(script_runtime_extras_comparison tests/script_runtime_extras_comparison.cpp)
target_link_libraries(script_runtime_extras_comparison PRIVATE SaGameCore)
set(SA_SCRIPT_RUNTIME_EXTRAS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the script runtime extras comparison")
if(SA_SCRIPT_RUNTIME_EXTRAS_EXE)
    set(script_runtime_extras_fixture "${CMAKE_CURRENT_BINARY_DIR}/script_runtime_extras_oracle/fixture.txt")
    sa_add_oracle(script_runtime_extras SCRIPT tools/prepare_script_runtime_extras_oracle.py OUTPUT "${script_runtime_extras_fixture}"
        ARGS "${SA_SCRIPT_RUNTIME_EXTRAS_EXE}" "${script_runtime_extras_fixture}"
        DEPENDS "${SA_SCRIPT_RUNTIME_EXTRAS_EXE}" FOR script_runtime_extras_comparison)
    add_test(NAME script_runtime_extras_executable_comparison COMMAND script_runtime_extras_comparison "${script_runtime_extras_fixture}")
else()
    add_test(NAME script_runtime_extras_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_SCRIPT_RUNTIME_EXTRAS_EXE is empty")
    set_tests_properties(script_runtime_extras_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
