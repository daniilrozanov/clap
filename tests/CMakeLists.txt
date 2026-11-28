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
clap_add_test(compile_annotations compile/accept_annotations.cpp COMPILE_ONLY)
clap_add_test(compile_settings compile/accept_settings.cpp COMPILE_ONLY)
clap_add_test(compile_argument compile/accept_argument.cpp COMPILE_ONLY)
clap_add_test(compile_header_order compile/accept_header_order.cpp COMPILE_ONLY)
clap_add_test(compile_api compile/accept_api.cpp COMPILE_ONLY)
clap_add_test(compile_fail_counter compile/fail_counter.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_constant compile/fail_constant.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: incompatible constant")
clap_add_test(compile_fail_constant_2 compile/fail_constant_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: incompatible constant")
clap_add_test(compile_fail_duplicate compile/fail_duplicate.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_2 compile/fail_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_3 compile/fail_duplicate_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_4 compile/fail_duplicate_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_5 compile/fail_duplicate_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_6 compile/fail_duplicate_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_7 compile/fail_duplicate_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_8 compile/fail_duplicate_8.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_9 compile/fail_duplicate_9.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_10 compile/fail_duplicate_10.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_duplicate_11 compile/fail_duplicate_11.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision compile/fail_builtin_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_2 compile/fail_builtin_collision_2.cpp COMPILE_ONLY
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
clap_add_test(compile_fail_unselected_child_2 compile/fail_unselected_child_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver")
clap_add_test(compile_fail_selector compile/fail_selector.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: selector requires a variant without an initializer")
clap_add_test(compile_fail_selector_2 compile/fail_selector_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: monostate must occur once as the first alternative")
clap_add_test(compile_fail_enum compile/fail_enum.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias")
clap_add_test(compile_fail_command_name compile/fail_command_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid command name")
clap_add_test(compile_fail_command_duplicate_1 compile/fail_command_duplicate_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias")
clap_add_test(compile_fail_remainder compile/fail_remainder.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: named fields are unreachable after immediate remainder")

clap_add_test(compile_fail_counter_alias_1 compile/fail_counter_alias_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_counter_alias_2 compile/fail_counter_alias_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_enum_action_1 compile/fail_enum_action_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_enum_action_2 compile/fail_enum_action_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_enum_action_3 compile/fail_enum_action_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_enum_action_4 compile/fail_enum_action_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_command_duplicate_2 compile/fail_command_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias")
clap_add_test(compile_fail_command_duplicate_3 compile/fail_command_duplicate_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias")
clap_add_test(compile_fail_command_duplicate_4 compile/fail_command_duplicate_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias")
clap_add_test(compile_fail_command_duplicate_5 compile/fail_command_duplicate_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias")
clap_add_test(compile_fail_command_duplicate_6 compile/fail_command_duplicate_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias")
clap_add_test(compile_fail_command_duplicate_7 compile/fail_command_duplicate_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias")
clap_add_test(compile_fail_builtin_duplicate_1 compile/fail_builtin_duplicate_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_duplicate_2 compile/fail_builtin_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_duplicate_3 compile/fail_builtin_duplicate_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_duplicate_4 compile/fail_builtin_duplicate_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_3 compile/fail_builtin_collision_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_4 compile/fail_builtin_collision_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_5 compile/fail_builtin_collision_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_6 compile/fail_builtin_collision_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_builtin_collision_7 compile/fail_builtin_collision_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name")
clap_add_test(compile_fail_enum_2 compile/fail_enum_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias")
clap_add_test(compile_fail_enum_3 compile/fail_enum_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias")
clap_add_test(compile_fail_enum_4 compile/fail_enum_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias")
clap_add_test(compile_fail_enum_5 compile/fail_enum_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias")
clap_add_test(compile_fail_member_2 compile/fail_member_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type")
clap_add_test(compile_fail_member_3 compile/fail_member_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type")
clap_add_test(compile_fail_member_4 compile/fail_member_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported instance member")
clap_add_test(compile_fail_member_5 compile/fail_member_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type")
clap_add_test(compile_fail_selector_3 compile/fail_selector_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_fail_selector_4 compile/fail_selector_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: monostate must occur once as the first alternative")
clap_add_test(compile_fail_selector_5 compile/fail_selector_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: selector requires a required single positional prefix")
clap_add_test(compile_fail_counter_2 compile/fail_counter_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_counter_3 compile/fail_counter_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_counter_4 compile/fail_counter_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_counter_5 compile/fail_counter_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter")
clap_add_test(compile_fail_policy_2 compile/fail_policy_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable")
clap_add_test(compile_fail_policy_3 compile/fail_policy_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable")
clap_add_test(compile_fail_remainder_2 compile/fail_remainder_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: remainder requires vector<string>")
clap_add_test(compile_fail_remainder_3 compile/fail_remainder_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_action_namespaces_1 compile/accept_action_namespaces_1.cpp COMPILE_ONLY)
clap_add_test(compile_command_names_1 compile/accept_command_names_1.cpp COMPILE_ONLY)
clap_add_test(compile_command_names_2 compile/accept_command_names_2.cpp COMPILE_ONLY)
clap_add_test(compile_builtin_names_1 compile/accept_builtin_names_1.cpp COMPILE_ONLY)
clap_add_test(compile_builtin_names_2 compile/accept_builtin_names_2.cpp COMPILE_ONLY)
clap_add_test(compile_builtin_names_3 compile/accept_builtin_names_3.cpp COMPILE_ONLY)
clap_add_test(compile_enum_1 compile/accept_enum_1.cpp COMPILE_ONLY)
