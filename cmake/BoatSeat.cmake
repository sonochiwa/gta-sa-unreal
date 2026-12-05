# sa-feature
# CTaskComplexGetOnBoatSeat (0x649210): docs/notes/boat_seat.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/BoatSeatTask.cpp)
add_executable(boat_seat_comparison tests/boat_seat_comparison.cpp)
target_link_libraries(boat_seat_comparison PRIVATE SaGameCore)
target_include_directories(boat_seat_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_BOAT_SEAT_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the boat seat comparison")
if(SA_BOAT_SEAT_EXE)
    set(boat_seat_fixture "${CMAKE_CURRENT_BINARY_DIR}/boat_seat_oracle/fixture.txt")
    sa_add_oracle(boat_seat SCRIPT tools/prepare_boat_seat_oracle.py OUTPUT "${boat_seat_fixture}"
        ARGS "${SA_BOAT_SEAT_EXE}" "${boat_seat_fixture}"
        DEPENDS "${SA_BOAT_SEAT_EXE}" FOR boat_seat_comparison)
    add_test(NAME boat_seat_executable_comparison COMMAND boat_seat_comparison "${boat_seat_fixture}")
else()
    add_test(NAME boat_seat_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_BOAT_SEAT_EXE is empty")
    set_tests_properties(boat_seat_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
