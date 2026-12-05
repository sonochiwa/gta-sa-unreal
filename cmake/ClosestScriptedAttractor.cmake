# sa-feature
# CTaskComplexUseClosestFreeScriptedAttractor (0x634740): docs/notes/closest_scripted_attractor.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/ClosestScriptedAttractor.cpp)
add_executable(closest_scripted_attractor_comparison tests/closest_scripted_attractor_comparison.cpp)
target_link_libraries(closest_scripted_attractor_comparison PRIVATE SaGameCore)
set(SA_CLOSEST_SCRIPTED_ATTRACTOR_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the closest scripted attractor comparison")
if(SA_CLOSEST_SCRIPTED_ATTRACTOR_EXE)
    set(closest_scripted_attractor_fixture "${CMAKE_CURRENT_BINARY_DIR}/closest_scripted_attractor_oracle/fixture.txt")
    sa_add_oracle(closest_scripted_attractor SCRIPT tools/prepare_closest_scripted_attractor_oracle.py OUTPUT "${closest_scripted_attractor_fixture}"
        ARGS "${SA_CLOSEST_SCRIPTED_ATTRACTOR_EXE}" "${closest_scripted_attractor_fixture}"
        DEPENDS "${SA_CLOSEST_SCRIPTED_ATTRACTOR_EXE}" FOR closest_scripted_attractor_comparison)
    add_test(NAME closest_scripted_attractor_executable_comparison COMMAND closest_scripted_attractor_comparison "${closest_scripted_attractor_fixture}")
else()
    add_test(NAME closest_scripted_attractor_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_CLOSEST_SCRIPTED_ATTRACTOR_EXE is empty")
    set_tests_properties(closest_scripted_attractor_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
