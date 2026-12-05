# sa-feature
# CTaskComplexWalkRoundCar (0x654280): docs/notes/walk_round_car_lifecycle.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/WalkRoundCarLifecycle.cpp)
add_executable(walk_round_car_lifecycle_comparison tests/walk_round_car_lifecycle_comparison.cpp)
target_link_libraries(walk_round_car_lifecycle_comparison PRIVATE SaGameCore)
set(SA_WALK_ROUND_CAR_LIFECYCLE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the walk round car lifecycle comparison")
if(SA_WALK_ROUND_CAR_LIFECYCLE_EXE)
    set(walk_round_car_lifecycle_fixture "${CMAKE_CURRENT_BINARY_DIR}/walk_round_car_lifecycle_oracle/fixture.txt")
    sa_add_oracle(walk_round_car_lifecycle SCRIPT tools/prepare_walk_round_car_lifecycle_oracle.py OUTPUT "${walk_round_car_lifecycle_fixture}"
        ARGS "${SA_WALK_ROUND_CAR_LIFECYCLE_EXE}" "${walk_round_car_lifecycle_fixture}"
        DEPENDS "${SA_WALK_ROUND_CAR_LIFECYCLE_EXE}" FOR walk_round_car_lifecycle_comparison)
    add_test(NAME walk_round_car_lifecycle_executable_comparison COMMAND walk_round_car_lifecycle_comparison "${walk_round_car_lifecycle_fixture}")
else()
    add_test(NAME walk_round_car_lifecycle_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_WALK_ROUND_CAR_LIFECYCLE_EXE is empty")
    set_tests_properties(walk_round_car_lifecycle_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
