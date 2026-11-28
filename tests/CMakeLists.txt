include("${PROJECT_SOURCE_DIR}/cmake/ClapTest.cmake")

clap_add_test(arguments_init arguments_init.cpp)
clap_add_test(checks argument_checks.cpp)
clap_add_test(kebab kebab.cpp)
clap_add_test(longnames longnames.cpp)
clap_add_test(optional optional.cpp)
clap_add_test(positional positional.cpp)
clap_add_test(shortnames shortnames.cpp)
clap_add_test(api "api.cpp;api_other.cpp")
clap_add_test(schema schema.cpp)

clap_add_test(compile_header compile/accept_header.cpp COMPILE_ONLY)
clap_add_test(compile_api compile/accept_api.cpp COMPILE_ONLY)
clap_add_test(compile_fail_counter compile/fail_counter.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_constant compile/fail_constant.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: incompatible constant")
clap_add_test(compile_fail_duplicate compile/fail_duplicate.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision compile/fail_builtin_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_action compile/fail_builtin_action.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: built-in names require explicit names without actions")
clap_add_test(compile_fail_builtin_implicit compile/fail_builtin_implicit.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: built-in names require explicit names without actions")
clap_add_test(compile_fail_builtin_empty compile/fail_builtin_empty.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: enabled built-in requires names")
clap_add_test(compile_fail_singleton compile/fail_singleton.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate singleton annotation")
clap_add_test(compile_fail_policy compile/fail_policy.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable")
clap_add_test(compile_fail_member compile/fail_member.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type")
clap_add_test(compile_fail_positional compile/fail_positional.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: required positional argument after optional")
clap_add_test(compile_fail_unselected_child compile/fail_unselected_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver")
clap_add_test(compile_fail_selector compile/fail_selector.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: selector requires a variant without an initializer")
clap_add_test(compile_fail_enum compile/fail_enum.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias")
clap_add_test(compile_fail_command_name compile/fail_command_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid command name")
clap_add_test(compile_fail_remainder compile/fail_remainder.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: named fields are unreachable after immediate remainder")
