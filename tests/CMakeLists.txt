function(mira_add_unit_test target_name source_file)
    qt_add_executable(${target_name} ${source_file})
    target_link_libraries(${target_name}
        PRIVATE
            Mira::Core
            Qt6::Test
    )
    mira_set_warnings(${target_name})
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

mira_add_unit_test(tst_command_builder tst_command_builder.cpp)
mira_add_unit_test(tst_format_util tst_format_util.cpp)
mira_add_unit_test(tst_database tst_database.cpp)
mira_add_unit_test(tst_settings tst_settings.cpp)
