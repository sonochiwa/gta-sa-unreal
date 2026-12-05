# sa-feature
# HitResponse and water/jump clones (0x638040): docs/notes/hit_response_clones.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/HitResponseTasks.cpp)
add_executable(hit_response_clones_comparison tests/hit_response_clones_comparison.cpp)
target_link_libraries(hit_response_clones_comparison PRIVATE SaGameCore)
target_include_directories(hit_response_clones_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_HIT_RESPONSE_CLONES_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the hit response clones comparison")
if(SA_HIT_RESPONSE_CLONES_EXE)
    set(hit_response_clones_fixture "${CMAKE_CURRENT_BINARY_DIR}/hit_response_clones_oracle/fixture.txt")
    sa_add_oracle(hit_response_clones SCRIPT tools/prepare_hit_response_clones_oracle.py OUTPUT "${hit_response_clones_fixture}"
        ARGS "${SA_HIT_RESPONSE_CLONES_EXE}" "${hit_response_clones_fixture}"
        DEPENDS "${SA_HIT_RESPONSE_CLONES_EXE}" FOR hit_response_clones_comparison)
    add_test(NAME hit_response_clones_executable_comparison COMMAND hit_response_clones_comparison "${hit_response_clones_fixture}")
else()
    add_test(NAME hit_response_clones_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_HIT_RESPONSE_CLONES_EXE is empty")
    set_tests_properties(hit_response_clones_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
