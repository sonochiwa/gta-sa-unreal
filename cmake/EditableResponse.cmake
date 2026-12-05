# sa-feature
# CEventEditableResponse lifecycle/social delivery: docs/notes/editable_response.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/EditableResponse.cpp)
add_executable(editable_response_comparison tests/editable_response_comparison.cpp)
target_link_libraries(editable_response_comparison PRIVATE SaGameCore)
set(SA_EDITABLE_RESPONSE_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the editable response comparison")
if(SA_EDITABLE_RESPONSE_EXE)
    set(editable_response_fixture "${CMAKE_CURRENT_BINARY_DIR}/editable_response_oracle/fixture.txt")
    sa_add_oracle(editable_response SCRIPT tools/prepare_editable_response_oracle.py OUTPUT "${editable_response_fixture}"
        ARGS "${SA_EDITABLE_RESPONSE_EXE}" "${editable_response_fixture}"
        DEPENDS "${SA_EDITABLE_RESPONSE_EXE}" FOR editable_response_comparison)
    add_test(NAME editable_response_executable_comparison COMMAND editable_response_comparison "${editable_response_fixture}")
else()
    add_test(NAME editable_response_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_EDITABLE_RESPONSE_EXE is empty")
    set_tests_properties(editable_response_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
