# sa-feature
# Global event delivery and gunshot events (0x4B5120): docs/notes/gunshot_global_events.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/GunshotGlobalEvents.cpp)
add_executable(gunshot_global_events_comparison tests/gunshot_global_events_comparison.cpp)
target_link_libraries(gunshot_global_events_comparison PRIVATE SaGameCore)
set(SA_GUNSHOT_GLOBAL_EVENTS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the gunshot global events comparison")
if(SA_GUNSHOT_GLOBAL_EVENTS_EXE)
    set(gunshot_global_events_fixture "${CMAKE_CURRENT_BINARY_DIR}/gunshot_global_events_oracle/fixture.txt")
    sa_add_oracle(gunshot_global_events SCRIPT tools/prepare_gunshot_global_events_oracle.py OUTPUT "${gunshot_global_events_fixture}"
        ARGS "${SA_GUNSHOT_GLOBAL_EVENTS_EXE}" "${gunshot_global_events_fixture}"
        DEPENDS "${SA_GUNSHOT_GLOBAL_EVENTS_EXE}" FOR gunshot_global_events_comparison)
    add_test(NAME gunshot_global_events_executable_comparison COMMAND gunshot_global_events_comparison "${gunshot_global_events_fixture}")
else()
    add_test(NAME gunshot_global_events_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_GUNSHOT_GLOBAL_EVENTS_EXE is empty")
    set_tests_properties(gunshot_global_events_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
