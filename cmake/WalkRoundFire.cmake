# sa-feature
# CTaskComplexWalkRoundFire (0x655720): docs/notes/walk_round_fire.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/WalkRoundFireTask.cpp)
add_executable(walk_round_fire_comparison tests/walk_round_fire_comparison.cpp)
target_link_libraries(walk_round_fire_comparison PRIVATE SaGameCore)
target_include_directories(walk_round_fire_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_WALK_ROUND_FIRE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the walk round fire comparison")
if(SA_WALK_ROUND_FIRE_EXE)
    set(walk_round_fire_fixture "${CMAKE_CURRENT_BINARY_DIR}/walk_round_fire_oracle/fixture.txt")
    sa_add_oracle(walk_round_fire SCRIPT tools/prepare_walk_round_fire_oracle.py OUTPUT "${walk_round_fire_fixture}"
        ARGS "${SA_WALK_ROUND_FIRE_EXE}" "${walk_round_fire_fixture}"
        DEPENDS "${SA_WALK_ROUND_FIRE_EXE}" FOR walk_round_fire_comparison)
    add_test(NAME walk_round_fire_executable_comparison COMMAND walk_round_fire_comparison "${walk_round_fire_fixture}")
else()
    add_test(NAME walk_round_fire_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_WALK_ROUND_FIRE_EXE is empty")
    set_tests_properties(walk_round_fire_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
