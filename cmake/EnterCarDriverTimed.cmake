# sa-feature
# CTaskComplexEnterCarAsDriverTimed (0x63AD70): docs/notes/enter_car_driver_timed.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/EnterCarDriverTimed.cpp)
add_executable(enter_car_driver_timed_comparison tests/enter_car_driver_timed_comparison.cpp)
target_link_libraries(enter_car_driver_timed_comparison PRIVATE SaGameCore)
set(SA_ENTER_CAR_DRIVER_TIMED_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the enter car driver timed comparison")
if(SA_ENTER_CAR_DRIVER_TIMED_EXE)
    set(enter_car_driver_timed_fixture "${CMAKE_CURRENT_BINARY_DIR}/enter_car_driver_timed_oracle/fixture.txt")
    sa_add_oracle(enter_car_driver_timed SCRIPT tools/prepare_enter_car_driver_timed_oracle.py OUTPUT "${enter_car_driver_timed_fixture}"
        ARGS "${SA_ENTER_CAR_DRIVER_TIMED_EXE}" "${enter_car_driver_timed_fixture}"
        DEPENDS "${SA_ENTER_CAR_DRIVER_TIMED_EXE}" FOR enter_car_driver_timed_comparison)
    add_test(NAME enter_car_driver_timed_executable_comparison COMMAND enter_car_driver_timed_comparison "${enter_car_driver_timed_fixture}")
else()
    add_test(NAME enter_car_driver_timed_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_ENTER_CAR_DRIVER_TIMED_EXE is empty")
    set_tests_properties(enter_car_driver_timed_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
