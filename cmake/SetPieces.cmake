# sa-feature
# CSetPieces, CWanted and CVehicleScanner (0x499500): docs/notes/set_pieces.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/SetPieces.cpp)
add_executable(set_pieces_comparison tests/set_pieces_comparison.cpp)
target_link_libraries(set_pieces_comparison PRIVATE SaGameCore)
set(SA_SET_PIECES_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the set pieces comparison")
if(SA_SET_PIECES_EXE)
    set(set_pieces_fixture "${CMAKE_CURRENT_BINARY_DIR}/set_pieces_oracle/fixture.txt")
    sa_add_oracle(set_pieces SCRIPT tools/prepare_set_pieces_oracle.py OUTPUT "${set_pieces_fixture}"
        ARGS "${SA_SET_PIECES_EXE}" "${set_pieces_fixture}"
        DEPENDS "${SA_SET_PIECES_EXE}" FOR set_pieces_comparison)
    add_test(NAME set_pieces_executable_comparison COMMAND set_pieces_comparison "${set_pieces_fixture}")
else()
    add_test(NAME set_pieces_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_SET_PIECES_EXE is empty")
    set_tests_properties(set_pieces_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
