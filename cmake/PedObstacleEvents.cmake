# sa-feature
# Potential obstacle and player group command events (0x4B6890): docs/notes/ped_obstacle_events.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/PedObstacleEvents.cpp)
add_executable(ped_obstacle_events_comparison tests/ped_obstacle_events_comparison.cpp)
target_link_libraries(ped_obstacle_events_comparison PRIVATE SaGameCore)
set(SA_PED_OBSTACLE_EVENTS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the ped obstacle events comparison")
if(SA_PED_OBSTACLE_EVENTS_EXE)
    set(ped_obstacle_events_fixture "${CMAKE_CURRENT_BINARY_DIR}/ped_obstacle_events_oracle/fixture.txt")
    sa_add_oracle(ped_obstacle_events SCRIPT tools/prepare_ped_obstacle_events_oracle.py OUTPUT "${ped_obstacle_events_fixture}"
        ARGS "${SA_PED_OBSTACLE_EVENTS_EXE}" "${ped_obstacle_events_fixture}"
        DEPENDS "${SA_PED_OBSTACLE_EVENTS_EXE}" FOR ped_obstacle_events_comparison)
    add_test(NAME ped_obstacle_events_executable_comparison COMMAND ped_obstacle_events_comparison "${ped_obstacle_events_fixture}")
else()
    add_test(NAME ped_obstacle_events_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_PED_OBSTACLE_EVENTS_EXE is empty")
    set_tests_properties(ped_obstacle_events_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
