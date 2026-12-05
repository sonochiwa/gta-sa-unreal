# sa-feature
# CPlayerInfo (0x56DBD0): docs/notes/player_info_helpers.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/PlayerInfoHelpers.cpp)
add_executable(player_info_helpers_comparison tests/player_info_helpers_comparison.cpp)
target_link_libraries(player_info_helpers_comparison PRIVATE SaGameCore)
set(SA_PLAYER_INFO_HELPERS_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the player info helpers comparison")
if(SA_PLAYER_INFO_HELPERS_EXE)
    set(player_info_helpers_fixture "${CMAKE_CURRENT_BINARY_DIR}/player_info_helpers_oracle/fixture.txt")
    sa_add_oracle(player_info_helpers SCRIPT tools/prepare_player_info_helpers_oracle.py OUTPUT "${player_info_helpers_fixture}"
        ARGS "${SA_PLAYER_INFO_HELPERS_EXE}" "${player_info_helpers_fixture}"
        DEPENDS "${SA_PLAYER_INFO_HELPERS_EXE}" FOR player_info_helpers_comparison)
    add_test(NAME player_info_helpers_executable_comparison COMMAND player_info_helpers_comparison "${player_info_helpers_fixture}")
else()
    add_test(NAME player_info_helpers_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_PLAYER_INFO_HELPERS_EXE is empty")
    set_tests_properties(player_info_helpers_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
