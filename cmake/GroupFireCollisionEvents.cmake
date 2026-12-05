# sa-feature
# Group fire and collision events (0x4B1050): docs/notes/group_fire_collision_events.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/GroupFireCollisionEvents.cpp)
add_executable(group_fire_collision_events_comparison tests/group_fire_collision_events_comparison.cpp)
target_link_libraries(group_fire_collision_events_comparison PRIVATE SaGameCore)
set(SA_GROUP_FIRE_COLLISION_EVENTS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the group fire collision events comparison")
if(SA_GROUP_FIRE_COLLISION_EVENTS_EXE)
    set(group_fire_collision_events_fixture "${CMAKE_CURRENT_BINARY_DIR}/group_fire_collision_events_oracle/fixture.txt")
    sa_add_oracle(group_fire_collision_events SCRIPT tools/prepare_group_fire_collision_events_oracle.py OUTPUT "${group_fire_collision_events_fixture}"
        ARGS "${SA_GROUP_FIRE_COLLISION_EVENTS_EXE}" "${group_fire_collision_events_fixture}"
        DEPENDS "${SA_GROUP_FIRE_COLLISION_EVENTS_EXE}" FOR group_fire_collision_events_comparison)
    add_test(NAME group_fire_collision_events_executable_comparison COMMAND group_fire_collision_events_comparison "${group_fire_collision_events_fixture}")
else()
    add_test(NAME group_fire_collision_events_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_GROUP_FIRE_COLLISION_EVENTS_EXE is empty")
    set_tests_properties(group_fire_collision_events_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
