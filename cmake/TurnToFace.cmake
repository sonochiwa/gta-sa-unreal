# sa-feature
# CTaskComplexTurnToFaceEntityOrCoord (0x66B9D0): docs/notes/turn_to_face.ru.md.
# Generated with tools/new_oracle.py; registered by cmake/Features.cmake.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/TurnToFaceTask.cpp)
add_executable(turn_to_face_comparison tests/turn_to_face_comparison.cpp)
target_link_libraries(turn_to_face_comparison PRIVATE SaGameCore)
target_include_directories(turn_to_face_comparison PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set(SA_TURN_TO_FACE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the turn to face comparison")
if(SA_TURN_TO_FACE_EXE)
    set(turn_to_face_fixture "${CMAKE_CURRENT_BINARY_DIR}/turn_to_face_oracle/fixture.txt")
    sa_add_oracle(turn_to_face SCRIPT tools/prepare_turn_to_face_oracle.py OUTPUT "${turn_to_face_fixture}"
        ARGS "${SA_TURN_TO_FACE_EXE}" "${turn_to_face_fixture}"
        DEPENDS "${SA_TURN_TO_FACE_EXE}" FOR turn_to_face_comparison)
    add_test(NAME turn_to_face_executable_comparison COMMAND turn_to_face_comparison "${turn_to_face_fixture}")
else()
    add_test(NAME turn_to_face_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_TURN_TO_FACE_EXE is empty")
    set_tests_properties(turn_to_face_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
