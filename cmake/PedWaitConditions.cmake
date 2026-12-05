# sa-feature
# WaitUntilLeaderAreaCodesMatch and WaitUntilPedIsInCar (0x649700): docs/notes/ped_wait_conditions.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/PedWaitConditions.cpp)
add_executable(ped_wait_conditions_comparison tests/ped_wait_conditions_comparison.cpp)
target_link_libraries(ped_wait_conditions_comparison PRIVATE SaGameCore)
set(SA_PED_WAIT_CONDITIONS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the ped wait conditions comparison")
if(SA_PED_WAIT_CONDITIONS_EXE)
    set(ped_wait_conditions_fixture "${CMAKE_CURRENT_BINARY_DIR}/ped_wait_conditions_oracle/fixture.txt")
    sa_add_oracle(ped_wait_conditions SCRIPT tools/prepare_ped_wait_conditions_oracle.py OUTPUT "${ped_wait_conditions_fixture}"
        ARGS "${SA_PED_WAIT_CONDITIONS_EXE}" "${ped_wait_conditions_fixture}"
        DEPENDS "${SA_PED_WAIT_CONDITIONS_EXE}" FOR ped_wait_conditions_comparison)
    add_test(NAME ped_wait_conditions_executable_comparison COMMAND ped_wait_conditions_comparison "${ped_wait_conditions_fixture}")
else()
    add_test(NAME ped_wait_conditions_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_PED_WAIT_CONDITIONS_EXE is empty")
    set_tests_properties(ped_wait_conditions_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
