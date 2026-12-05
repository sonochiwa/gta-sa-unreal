# sa-feature
# CTaskComplexScreamInCarThenLeave (0x63C240): docs/notes/scream_in_car.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/ScreamInCar.cpp)
add_executable(scream_in_car_comparison tests/scream_in_car_comparison.cpp)
target_link_libraries(scream_in_car_comparison PRIVATE SaGameCore)
set(SA_SCREAM_IN_CAR_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the scream in car comparison")
if(SA_SCREAM_IN_CAR_EXE)
    set(scream_in_car_fixture "${CMAKE_CURRENT_BINARY_DIR}/scream_in_car_oracle/fixture.txt")
    sa_add_oracle(scream_in_car SCRIPT tools/prepare_scream_in_car_oracle.py OUTPUT "${scream_in_car_fixture}"
        ARGS "${SA_SCREAM_IN_CAR_EXE}" "${scream_in_car_fixture}"
        DEPENDS "${SA_SCREAM_IN_CAR_EXE}" FOR scream_in_car_comparison)
    add_test(NAME scream_in_car_executable_comparison COMMAND scream_in_car_comparison "${scream_in_car_fixture}")
else()
    add_test(NAME scream_in_car_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_SCREAM_IN_CAR_EXE is empty")
    set_tests_properties(scream_in_car_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
