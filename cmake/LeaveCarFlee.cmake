# sa-feature
# Leave car and flee task (0x63BF90): docs/notes/leave_car_flee.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/LeaveCarFlee.cpp)
add_executable(leave_car_flee_comparison tests/leave_car_flee_comparison.cpp)
target_link_libraries(leave_car_flee_comparison PRIVATE SaGameCore)
set(SA_LEAVE_CAR_FLEE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the leave car flee comparison")
if(SA_LEAVE_CAR_FLEE_EXE)
    set(leave_car_flee_fixture "${CMAKE_CURRENT_BINARY_DIR}/leave_car_flee_oracle/fixture.txt")
    sa_add_oracle(leave_car_flee SCRIPT tools/prepare_leave_car_flee_oracle.py OUTPUT "${leave_car_flee_fixture}"
        ARGS "${SA_LEAVE_CAR_FLEE_EXE}" "${leave_car_flee_fixture}"
        DEPENDS "${SA_LEAVE_CAR_FLEE_EXE}" FOR leave_car_flee_comparison)
    add_test(NAME leave_car_flee_executable_comparison COMMAND leave_car_flee_comparison "${leave_car_flee_fixture}")
else()
    add_test(NAME leave_car_flee_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_LEAVE_CAR_FLEE_EXE is empty")
    set_tests_properties(leave_car_flee_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
