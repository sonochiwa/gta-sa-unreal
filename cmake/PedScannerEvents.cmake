# sa-feature
# Revived, perception constructors and scanner controls (0x4AECB0): docs/notes/ped_scanner_events.ru.md.
# Registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/PedScannerEvents.cpp)
add_executable(ped_scanner_events_comparison tests/ped_scanner_events_comparison.cpp)
target_link_libraries(ped_scanner_events_comparison PRIVATE SaGameCore)
set(SA_PED_SCANNER_EVENTS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the ped scanner events comparison")
if(SA_PED_SCANNER_EVENTS_EXE)
    set(ped_scanner_events_fixture "${CMAKE_CURRENT_BINARY_DIR}/ped_scanner_events_oracle/fixture.txt")
    sa_add_oracle(ped_scanner_events SCRIPT tools/prepare_ped_scanner_events_oracle.py OUTPUT "${ped_scanner_events_fixture}"
        ARGS "${SA_PED_SCANNER_EVENTS_EXE}" "${ped_scanner_events_fixture}"
        DEPENDS "${SA_PED_SCANNER_EVENTS_EXE}" FOR ped_scanner_events_comparison)
    add_test(NAME ped_scanner_events_executable_comparison COMMAND ped_scanner_events_comparison "${ped_scanner_events_fixture}")
else()
    add_test(NAME ped_scanner_events_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_PED_SCANNER_EVENTS_EXE is empty")
    set_tests_properties(ped_scanner_events_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
