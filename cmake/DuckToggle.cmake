# sa-feature
# Duck toggle and evasive clones (0x62F6E0): docs/notes/duck_toggle.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/DuckToggleTask.cpp)
add_executable(duck_toggle_comparison tests/duck_toggle_comparison.cpp)
target_link_libraries(duck_toggle_comparison PRIVATE SaGameCore)
target_include_directories(duck_toggle_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_DUCK_TOGGLE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the duck toggle comparison")
if(SA_DUCK_TOGGLE_EXE)
    set(duck_toggle_fixture "${CMAKE_CURRENT_BINARY_DIR}/duck_toggle_oracle/fixture.txt")
    sa_add_oracle(duck_toggle SCRIPT tools/prepare_duck_toggle_oracle.py OUTPUT "${duck_toggle_fixture}"
        ARGS "${SA_DUCK_TOGGLE_EXE}" "${duck_toggle_fixture}"
        DEPENDS "${SA_DUCK_TOGGLE_EXE}" FOR duck_toggle_comparison)
    add_test(NAME duck_toggle_executable_comparison COMMAND duck_toggle_comparison "${duck_toggle_fixture}")
else()
    add_test(NAME duck_toggle_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_DUCK_TOGGLE_EXE is empty")
    set_tests_properties(duck_toggle_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
