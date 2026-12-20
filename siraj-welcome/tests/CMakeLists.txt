add_executable(test_siraj_welcome
    test_siraj_welcome.cpp
)

target_compile_definitions(test_siraj_welcome PRIVATE
    QT_NO_KEYWORDS
    SIRAJ_KF6CONFIG_MAJOR=${KF6Config_VERSION_MAJOR}
    SIRAJ_KF6CONFIG_MINOR=${KF6Config_VERSION_MINOR}
)

target_link_libraries(test_siraj_welcome PRIVATE
    siraj_welcome_core
    Qt6::Test
)

add_test(NAME test_siraj_welcome COMMAND test_siraj_welcome)
