# sa-feature
# SexyPed, SexyVehicle and SoundQuiet events (0x4B5240): docs/notes/attention_quiet_events.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/AttentionQuietEvents.cpp)
add_executable(attention_quiet_events_comparison tests/attention_quiet_events_comparison.cpp)
target_link_libraries(attention_quiet_events_comparison PRIVATE SaGameCore)
set(SA_ATTENTION_QUIET_EVENTS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the attention quiet events comparison")
if(SA_ATTENTION_QUIET_EVENTS_EXE)
    set(attention_quiet_events_fixture "${CMAKE_CURRENT_BINARY_DIR}/attention_quiet_events_oracle/fixture.txt")
    sa_add_oracle(attention_quiet_events SCRIPT tools/prepare_attention_quiet_events_oracle.py OUTPUT "${attention_quiet_events_fixture}"
        ARGS "${SA_ATTENTION_QUIET_EVENTS_EXE}" "${attention_quiet_events_fixture}"
        DEPENDS "${SA_ATTENTION_QUIET_EVENTS_EXE}" FOR attention_quiet_events_comparison)
    add_test(NAME attention_quiet_events_executable_comparison COMMAND attention_quiet_events_comparison "${attention_quiet_events_fixture}")
else()
    add_test(NAME attention_quiet_events_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_ATTENTION_QUIET_EVENTS_EXE is empty")
    set_tests_properties(attention_quiet_events_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
