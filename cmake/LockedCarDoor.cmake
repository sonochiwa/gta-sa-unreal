# sa-feature
# CTaskSimpleCarOpenLockedDoorFromOutside (0x646070): docs/notes/locked_car_door.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/LockedCarDoorTask.cpp)
add_executable(locked_car_door_comparison tests/locked_car_door_comparison.cpp)
target_link_libraries(locked_car_door_comparison PRIVATE SaGameCore)
target_include_directories(locked_car_door_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_LOCKED_CAR_DOOR_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the locked car door comparison")
if(SA_LOCKED_CAR_DOOR_EXE)
    set(locked_car_door_fixture "${CMAKE_CURRENT_BINARY_DIR}/locked_car_door_oracle/fixture.txt")
    sa_add_oracle(locked_car_door SCRIPT tools/prepare_locked_car_door_oracle.py OUTPUT "${locked_car_door_fixture}"
        ARGS "${SA_LOCKED_CAR_DOOR_EXE}" "${locked_car_door_fixture}"
        DEPENDS "${SA_LOCKED_CAR_DOOR_EXE}" FOR locked_car_door_comparison)
    add_test(NAME locked_car_door_executable_comparison COMMAND locked_car_door_comparison "${locked_car_door_fixture}")
else()
    add_test(NAME locked_car_door_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_LOCKED_CAR_DOOR_EXE is empty")
    set_tests_properties(locked_car_door_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
