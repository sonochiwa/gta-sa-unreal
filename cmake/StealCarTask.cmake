# sa-feature
# CTaskComplexStealCar (0x63B7D0): docs/notes/steal_car_task.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/StealCarTask.cpp)
add_executable(steal_car_task_comparison tests/steal_car_task_comparison.cpp)
target_link_libraries(steal_car_task_comparison PRIVATE SaGameCore)
set(SA_STEAL_CAR_TASK_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the steal car task comparison")
if(SA_STEAL_CAR_TASK_EXE)
    set(steal_car_task_fixture "${CMAKE_CURRENT_BINARY_DIR}/steal_car_task_oracle/fixture.txt")
    sa_add_oracle(steal_car_task SCRIPT tools/prepare_steal_car_task_oracle.py OUTPUT "${steal_car_task_fixture}"
        ARGS "${SA_STEAL_CAR_TASK_EXE}" "${steal_car_task_fixture}"
        DEPENDS "${SA_STEAL_CAR_TASK_EXE}" FOR steal_car_task_comparison)
    add_test(NAME steal_car_task_executable_comparison COMMAND steal_car_task_comparison "${steal_car_task_fixture}")
else()
    add_test(NAME steal_car_task_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_STEAL_CAR_TASK_EXE is empty")
    set_tests_properties(steal_car_task_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
