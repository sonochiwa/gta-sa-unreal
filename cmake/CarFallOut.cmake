# sa-feature
# CTaskSimpleCarFallOut (0x648D60): docs/notes/car_fall_out.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/CarFallOut.cpp)
add_executable(car_fall_out_comparison tests/car_fall_out_comparison.cpp)
target_link_libraries(car_fall_out_comparison PRIVATE SaGameCore)
set(SA_CAR_FALL_OUT_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the car fall out comparison")
if(SA_CAR_FALL_OUT_EXE)
    set(car_fall_out_fixture "${CMAKE_CURRENT_BINARY_DIR}/car_fall_out_oracle/fixture.txt")
    sa_add_oracle(car_fall_out SCRIPT tools/prepare_car_fall_out_oracle.py OUTPUT "${car_fall_out_fixture}"
        ARGS "${SA_CAR_FALL_OUT_EXE}" "${car_fall_out_fixture}"
        DEPENDS "${SA_CAR_FALL_OUT_EXE}" FOR car_fall_out_comparison)
    add_test(NAME car_fall_out_executable_comparison COMMAND car_fall_out_comparison "${car_fall_out_fixture}")
else()
    add_test(NAME car_fall_out_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_CAR_FALL_OUT_EXE is empty")
    set_tests_properties(car_fall_out_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
