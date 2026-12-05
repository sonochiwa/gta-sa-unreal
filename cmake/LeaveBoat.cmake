# sa-feature
# CTaskComplexLeaveBoat (0x63BB60): docs/notes/leave_boat.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/LeaveBoat.cpp)
add_executable(leave_boat_comparison tests/leave_boat_comparison.cpp)
target_link_libraries(leave_boat_comparison PRIVATE SaGameCore)
set(SA_LEAVE_BOAT_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the leave boat comparison")
if(SA_LEAVE_BOAT_EXE)
    set(leave_boat_fixture "${CMAKE_CURRENT_BINARY_DIR}/leave_boat_oracle/fixture.txt")
    sa_add_oracle(leave_boat SCRIPT tools/prepare_leave_boat_oracle.py OUTPUT "${leave_boat_fixture}"
        ARGS "${SA_LEAVE_BOAT_EXE}" "${leave_boat_fixture}"
        DEPENDS "${SA_LEAVE_BOAT_EXE}" FOR leave_boat_comparison)
    add_test(NAME leave_boat_executable_comparison COMMAND leave_boat_comparison "${leave_boat_fixture}")
else()
    add_test(NAME leave_boat_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_LEAVE_BOAT_EXE is empty")
    set_tests_properties(leave_boat_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
