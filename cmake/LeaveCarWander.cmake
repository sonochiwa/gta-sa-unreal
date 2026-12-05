# sa-feature
# Leave car and wander task (0x63BDD0): docs/notes/leave_car_wander.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/LeaveCarWander.cpp)
add_executable(leave_car_wander_comparison tests/leave_car_wander_comparison.cpp)
target_link_libraries(leave_car_wander_comparison PRIVATE SaGameCore)
set(SA_LEAVE_CAR_WANDER_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the leave car wander comparison")
if(SA_LEAVE_CAR_WANDER_EXE)
    set(leave_car_wander_fixture "${CMAKE_CURRENT_BINARY_DIR}/leave_car_wander_oracle/fixture.txt")
    sa_add_oracle(leave_car_wander SCRIPT tools/prepare_leave_car_wander_oracle.py OUTPUT "${leave_car_wander_fixture}"
        ARGS "${SA_LEAVE_CAR_WANDER_EXE}" "${leave_car_wander_fixture}"
        DEPENDS "${SA_LEAVE_CAR_WANDER_EXE}" FOR leave_car_wander_comparison)
    add_test(NAME leave_car_wander_executable_comparison COMMAND leave_car_wander_comparison "${leave_car_wander_fixture}")
else()
    add_test(NAME leave_car_wander_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_LEAVE_CAR_WANDER_EXE is empty")
    set_tests_properties(leave_car_wander_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
