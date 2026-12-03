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
clap_add_test(example_support example_support.cpp)

clap_add_test(parse_api_contract parse/argv/api_contract.cpp)
clap_add_test(parse_initialization_base parse/argv/initialization_base.cpp)
clap_add_test(parse_positional_fixed parse/argv/positional_fixed.cpp)
clap_add_test(parse_conversion_integer parse/argv/conversion_integer.cpp)
clap_add_test(parse_conversion_floating parse/argv/conversion_floating.cpp)
clap_add_test(parse_conversion_boolean_char parse/argv/conversion_boolean_char.cpp)
clap_add_test(parse_lexical_negative parse/argv/lexical_negative.cpp)
clap_add_test(parse_long_values parse/argv/long_values.cpp)
clap_add_test(parse_long_flags parse/argv/long_flags.cpp)
clap_add_test(parse_long_lookup parse/argv/long_lookup.cpp)
clap_add_test(parse_short_options parse/argv/short_options.cpp)
clap_add_test(parse_short_groups parse/argv/short_groups.cpp)
clap_add_test(parse_mixed_flags parse/argv/mixed_flags.cpp)
clap_add_test(parse_mixed_values parse/argv/mixed_values.cpp)
clap_add_test(parse_presence_named parse/argv/presence_named.cpp)
clap_add_test(parse_positional_optional parse/argv/positional_optional.cpp)
clap_add_test(parse_positional_collection parse/argv/positional_collection.cpp)
clap_add_test(parse_collections_named parse/argv/collections_named.cpp)
clap_add_test(parse_conversion_enum parse/argv/conversion_enum.cpp)
clap_add_test(parse_constant_actions parse/argv/constant_actions.cpp)
clap_add_test(parse_counters parse/argv/counters.cpp)
clap_add_test(parse_repeat_policy parse/argv/repeat_policy.cpp)
clap_add_test(parse_negative_names parse/argv/negative_names.cpp)
clap_add_test(parse_separator parse/argv/separator.cpp)
clap_add_test(parse_remainder parse/argv/remainder.cpp)
clap_add_test(parse_help_order parse/argv/help_order.cpp)
clap_add_test(parse_help_content parse/argv/help_content.cpp)
clap_add_test(parse_builtin_settings parse/argv/builtin_settings.cpp)
clap_add_test(parse_terminal_modes parse/argv/terminal_modes.cpp)
clap_add_test(parse_commands_selection parse/argv/commands_selection.cpp)
clap_add_test(parse_commands_scope parse/argv/commands_scope.cpp)
clap_add_test(parse_commands_nested parse/argv/commands_nested.cpp)
clap_add_test(parse_commands_initialization parse/argv/commands_initialization.cpp)
clap_add_test(parse_commands_help parse/argv/commands_help.cpp)
clap_add_test(parse_commands_modes parse/argv/commands_modes.cpp)
clap_add_test(parse_commands_settings parse/argv/commands_settings.cpp)
clap_add_test(parse_integration parse/argv/integration.cpp)
clap_add_test(parse_span_api_contract parse/span/api_contract.cpp)
clap_add_test(parse_span_positional_indices parse/span/positional_and_indices.cpp)
clap_add_test(parse_span_text_bytes parse/span/text_bytes.cpp)
clap_add_test(parse_span_named_indices parse/span/named_and_indices.cpp)
clap_add_test(parse_span_collections parse/span/collections.cpp)
clap_add_test(parse_span_enums parse/span/enums.cpp)
clap_add_test(parse_span_modes parse/span/modes.cpp)
clap_add_test(parse_span_outcomes parse/span/outcomes.cpp)
clap_add_test(parse_span_commands parse/span/commands.cpp)
clap_add_test(parse_numeric_edges parse/argv/numeric_edges.cpp)
clap_add_test(parse_diagnostic_order parse/argv/diagnostic_order.cpp)
clap_add_test(parse_commands_lifetime parse/argv/commands_lifetime.cpp)
clap_add_test(parse_metadata_bytes parse/span/metadata_bytes.cpp)
clap_add_test(parse_errors parse/errors.cpp)
clap_add_test(parse_noexcept_allocations parse/noexcept/allocations.cpp)
clap_add_test(parse_noexcept_schema parse/noexcept/schema.cpp)
clap_add_test(parse_noexcept_commands parse/noexcept/commands.cpp)

clap_add_test(compile_header compile/accept_header.cpp COMPILE_ONLY)
clap_add_test(compile_annotations compile/accept_annotations.cpp COMPILE_ONLY)
clap_add_test(compile_settings compile/accept_settings.cpp COMPILE_ONLY)
clap_add_test(compile_argument compile/accept_argument.cpp COMPILE_ONLY)
clap_add_test(compile_nothrow compile/accept_nothrow.cpp COMPILE_ONLY)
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
clap_add_test(compile_fail_enum_6 compile/fail_enum_6.cpp COMPILE_ONLY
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
