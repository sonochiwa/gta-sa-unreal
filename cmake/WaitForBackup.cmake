# sa-feature
# CTaskComplexWaitForBackup (0x697290): docs/notes/wait_for_backup.ru.md.

target_sources(SaGameCore PRIVATE Source/SaGameCore/Private/WaitForBackup.cpp)
add_executable(wait_for_backup_comparison tests/wait_for_backup_comparison.cpp)
target_link_libraries(wait_for_backup_comparison PRIVATE SaGameCore)
set(SA_WAIT_FOR_BACKUP_EXE "" CACHE FILEPATH "Reviewed gta_sa.exe for the wait for backup comparison")
if(SA_WAIT_FOR_BACKUP_EXE)
    set(wait_for_backup_fixture "${CMAKE_CURRENT_BINARY_DIR}/wait_for_backup_oracle/fixture.txt")
    sa_add_oracle(wait_for_backup SCRIPT tools/prepare_wait_for_backup_oracle.py OUTPUT "${wait_for_backup_fixture}"
        ARGS "${SA_WAIT_FOR_BACKUP_EXE}" "${wait_for_backup_fixture}"
        DEPENDS "${SA_WAIT_FOR_BACKUP_EXE}" FOR wait_for_backup_comparison)
    add_test(NAME wait_for_backup_executable_comparison COMMAND wait_for_backup_comparison "${wait_for_backup_fixture}")
else()
    add_test(NAME wait_for_backup_executable_comparison COMMAND "${CMAKE_COMMAND}" -E echo "SKIP: SA_WAIT_FOR_BACKUP_EXE is empty")
    set_tests_properties(wait_for_backup_executable_comparison PROPERTIES SKIP_REGULAR_EXPRESSION "SKIP:")
endif()
