include("${PROJECT_SOURCE_DIR}/cmake/ClapTest.cmake")

clap_add_test(kebab kebab.cpp)
clap_add_test(api "api.cpp;api_other.cpp")
clap_add_test(schema schema.cpp)
clap_add_test(help_formatting help/formatting.cpp)
clap_add_test(example_support example_support.cpp)

if(CLAP_BUILD_EXAMPLES)
    function(check_example name example expected)
        add_test(NAME "examples::${name}" COMMAND clap_example_${example} ${ARGN})
        set_tests_properties("examples::${name}" PROPERTIES PASS_REGULAR_EXPRESSION "${expected}")
    endfunction()

    check_example(filenames 03_files [=[files = \["a,b", "-c"\]]=] out -- a,b -c)
    check_example(build_options 04_build_options
        [=[include = \["a,b", "lib"\].*define = \["PAIR=x,y", "DEBUG"\]]=]
        main.cpp -Ia,b --include lib -DPAIR=x,y --define DEBUG)
    check_example(git_repository 07_git
        [=[path = \["a,b", "sub"\].*config = \["a.b=x,y", "c.d"\]]=]
        -C a,b -C sub -c a.b=x,y -c c.d status)
    check_example(git_commit 07_git [[message = \["Hello, world!", "Body"\].*edit = true]]
        commit -m "Hello, world!" --message=Body --no-edit -e)
    check_example(git_add 07_git [=[pathspec = \["a,b", "-c"\]]=] add -- a,b -c)
    check_example(docker_run 08_docker
        [=[environment = \["A=x,y", "B=z"\].*volume = \["/src:/dst:ro,z"\].*command = \["--help"\]]=]
        run -e A=x,y --env=B=z -v /src:/dst:ro,z alpine --help)
    check_example(mv_paths 09_mv [[sources = \["a,b", "c"\].*destination = "d,e"]] a,b c d,e)
    check_example(mv_overwrite 09_mv [[overwrite = "interactive"]] -fn --interactive a b)
    check_example(ssh_tty 10_ssh [[force_tty = 2.*jump_host = "a,b"]] -tt -J a,b host)
    check_example(ssh_duplicate_jump 10_ssh [[parse_errc::repeated_argument]] -J a -J b host)
    check_example(ssh_port 10_ssh [[parse_errc::invalid_value]] -p 65536 host)
endif()

clap_add_test(parse_api_contract parse/api_contract.cpp)
clap_add_test(parse_initialization_base parse/initialization.cpp)
clap_add_test(parse_integration parse/integration.cpp)

clap_add_test(parse_help_order parse/builtins/help_order.cpp)
clap_add_test(parse_help_content parse/builtins/help_content.cpp)
clap_add_test(parse_builtin_settings parse/builtins/settings.cpp)
clap_add_test(parse_terminal_modes parse/builtins/terminal_modes.cpp)

clap_add_test(parse_commands_selection parse/commands/selection.cpp)
clap_add_test(parse_commands_scope parse/commands/scope.cpp)
clap_add_test(parse_commands_nested parse/commands/nested.cpp)
clap_add_test(parse_commands_initialization parse/commands/initialization.cpp)
clap_add_test(parse_commands_lifetime parse/commands/lifetime.cpp)
clap_add_test(parse_commands_help parse/commands/help.cpp)
clap_add_test(parse_commands_modes parse/commands/modes.cpp)
clap_add_test(parse_commands_settings parse/commands/settings.cpp)

clap_add_test(parse_conversion_string parse/conversion/string.cpp)
clap_add_test(parse_conversion_filesystem_path parse/conversion/filesystem_path.cpp)
clap_add_test(parse_conversion_integer parse/conversion/integer.cpp)
clap_add_test(parse_conversion_floating parse/conversion/floating.cpp)
clap_add_test(parse_conversion_boolean_char parse/conversion/boolean_char.cpp)
clap_add_test(parse_conversion_enum parse/conversion/enum.cpp)

clap_add_test(parse_errors
    "parse/diagnostics/structured.cpp;parse/diagnostics/choices.cpp;parse/diagnostics/scanners.cpp")
clap_add_test(parse_diagnostic_order parse/diagnostics/precedence.cpp)

clap_add_test(parse_long_lookup parse/long_arg/lookup.cpp)
clap_add_test(parse_long_values parse/long_arg/values.cpp)
clap_add_test(parse_long_flags parse/long_arg/flags.cpp)

clap_add_test(parse_presence_named parse/named_arg/presence.cpp)
clap_add_test(parse_collections_named parse/named_arg/collections.cpp)
clap_add_test(parse_constant_actions parse/named_arg/constant_actions.cpp)
clap_add_test(parse_counters parse/named_arg/counters.cpp)
clap_add_test(parse_repeat_policy parse/named_arg/repeat_policy.cpp)
clap_add_test(parse_negative_names parse/named_arg/negative_names.cpp)

clap_add_test(parse_noexcept_schema parse/noexcept/schema.cpp)
clap_add_test(parse_noexcept_commands parse/noexcept/commands.cpp)
clap_add_test(parse_noexcept_allocations parse/noexcept/allocations.cpp)

clap_add_test(parse_positional_fixed parse/positional/fixed.cpp)
clap_add_test(parse_positional_optional parse/positional/optional.cpp)
clap_add_test(parse_positional_collection parse/positional/collection.cpp)

clap_add_test(parse_mixed_flags parse/routing/mixed_flags.cpp)
clap_add_test(parse_mixed_values parse/routing/mixed_values.cpp)
clap_add_test(parse_lexical_negative parse/routing/negative_numbers.cpp)
clap_add_test(parse_separator parse/routing/separator.cpp)
clap_add_test(parse_remainder parse/routing/remainder.cpp)

clap_add_test(parse_short_options parse/short_arg/options.cpp)
clap_add_test(parse_short_groups parse/short_arg/groups.cpp)

# Only the runtime parser tests share this header. Compile probes must control their first include.
if(NOT CMAKE_DISABLE_PRECOMPILE_HEADERS)
    target_precompile_headers(parse_api_contract PRIVATE parse/support.hpp)
    get_property(parser_tests DIRECTORY PROPERTY BUILDSYSTEM_TARGETS)
    list(FILTER parser_tests INCLUDE REGEX "^parse_")
    list(REMOVE_ITEM parser_tests parse_api_contract)
    foreach(test IN LISTS parser_tests)
        target_precompile_headers(${test} REUSE_FROM parse_api_contract)
    endforeach()
endif()

# Compile fixture and public headers
clap_add_test(compile_header compile/accept_header.cpp COMPILE_ONLY)
set_tests_properties(compile_header PROPERTIES FIXTURES_SETUP clap_compile_environment)
clap_add_test(compile_header_order compile/accept_header_order.cpp COMPILE_ONLY)
clap_add_test(compile_api compile/accept_api.cpp COMPILE_ONLY)
clap_add_test(compile_parse_error compile/accept_parse_error.cpp COMPILE_ONLY)
clap_add_test(compile_annotations compile/accept_annotations.cpp COMPILE_ONLY)
clap_add_test(compile_settings compile/accept_settings.cpp COMPILE_ONLY)
clap_add_test(compile_argument compile/accept_argument.cpp COMPILE_ONLY)

# Long-option spellings
clap_add_test(compile_long_arg_empty_name compile/fail_long_arg_empty_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")
clap_add_test(compile_long_arg_leading_hyphen compile/fail_long_arg_leading_hyphen.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name \"-name\" on Args.value (explicit long_arg): omit leading dashes")
clap_add_test(compile_long_arg_leading_underscore compile/fail_long_arg_leading_underscore.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")
clap_add_test(compile_long_arg_leading_dot compile/fail_long_arg_leading_dot.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")
clap_add_test(compile_long_arg_space_in_name compile/fail_long_arg_space_in_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name \"two words\" on Args.value (explicit long_arg): use only ASCII letters, digits, '-', '_' or '.'")
clap_add_test(compile_long_arg_equals_in_name compile/fail_long_arg_equals_in_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")
clap_add_test(compile_long_arg_slash_in_name compile/fail_long_arg_slash_in_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")
clap_add_test(compile_long_arg_unicode_name compile/fail_long_arg_unicode_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name")

# Short-option spellings
clap_add_test(compile_short_arg_digit_name compile/accept_short_arg_digit_name.cpp COMPILE_ONLY)
clap_add_test(compile_short_arg_inferred_underscore compile/fail_short_arg_inferred_underscore.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid short name \"_\" on Args._value (inferred short_arg): expected an ASCII letter or digit")
clap_add_test(compile_short_arg_hyphen compile/fail_short_arg_hyphen.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid short name \"-\" on args.flag (explicit short_arg): expected visible ASCII except '-'")
clap_add_test(compile_short_arg_non_ascii_name compile/fail_short_arg_non_ascii_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid short name")

# Positional collection minima
clap_add_test(compile_min_items_named compile/fail_min_items_named.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: min_items requires an ordinary positional vector on Invalid.values")
clap_add_test(compile_min_items_negative compile/fail_min_items_negative.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: min_items requires a nonnegative size on Invalid.values")
clap_add_test(compile_min_items_duplicate compile/fail_min_items_duplicate.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate singleton annotation min_items on Invalid.values")
clap_add_test(compile_min_items_factory compile/fail_min_items_factory.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: annotation factory must be called: min_items on Invalid.values")
clap_add_test(compile_min_items_noninteger compile/fail_min_items_noninteger.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "no match for call")

# Positional layouts, selectors, and remainders
clap_add_test(compile_positional_collection_before_scalar compile/accept_positional_collection_before_scalar.cpp COMPILE_ONLY)
clap_add_test(compile_fail_positional compile/fail_positional.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: required positional argument after optional: Bad.second follows Bad.first")
clap_add_test(compile_positional_multiple_collections compile/fail_positional_multiple_collections.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_collection_before_optional compile/fail_positional_collection_before_optional.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_collection_before_default compile/fail_positional_collection_before_default.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_collection_suffix_optional compile/fail_positional_collection_suffix_optional.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_collection_suffix_optional_prefix compile/fail_positional_collection_suffix_optional_prefix.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: required positional argument after optional: args.tail follows args.prefix")
clap_add_test(compile_positional_collection_suffix_default_prefix compile/fail_positional_collection_suffix_default_prefix.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: required positional argument after optional")
clap_add_test(compile_positional_collection_suffix_second_collection compile/fail_positional_collection_suffix_second_collection.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector: args.more follows args.values")
clap_add_test(compile_positional_collection_suffix_selector compile/fail_positional_collection_suffix_selector.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_collection_suffix_remainder compile/fail_positional_collection_suffix_remainder.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_selector_before_collection compile/fail_positional_selector_before_collection.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector: args.values follows args.command")
clap_add_test(compile_fail_selector compile/fail_selector.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: selector requires a variant without an initializer on Bad.command")
clap_add_test(compile_fail_selector_2 compile/fail_selector_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: monostate must occur once as the first alternative on Bad.command: found at index 1")
clap_add_test(compile_fail_selector_4 compile/fail_selector_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: monostate must occur once as the first alternative")
clap_add_test(compile_fail_selector_3 compile/fail_selector_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector: Bad.second follows Bad.first")
clap_add_test(compile_fail_selector_5 compile/fail_selector_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: selector requires a required single positional prefix: Bad.command follows Bad.prefix")
clap_add_test(compile_fail_remainder compile/fail_remainder.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: named fields are unreachable after immediate remainder: Bad.tail conflicts with Bad.verbose")
clap_add_test(compile_fail_remainder_2 compile/fail_remainder_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: remainder requires vector on Bad.tail")
clap_add_test(compile_fail_remainder_3 compile/fail_remainder_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector")
clap_add_test(compile_positional_remainder_before_scalar compile/fail_positional_remainder_before_scalar.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: positional argument after a tail or selector: args.tail follows args.rest")

# Vector receivers and delimiters
clap_add_test(compile_named_arg_boolean_collection compile/fail_named_arg_boolean_collection.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: named vector<bool> is not supported on Args.values")
clap_add_test(compile_delimiter compile/fail_delimiter.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: delimiter requires an ordinary vector on Invalid.value")
clap_add_test(compile_delimiter_setting compile/fail_delimiter_setting.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: delimiter must be empty or one byte on settings::delimiter")
clap_add_test(compile_delimiter_child compile/fail_delimiter_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: delimiter must be empty or one byte on Child.values")

# Enum aliases and generated flags
clap_add_test(compile_enum_1 compile/accept_enum_1.cpp COMPILE_ONLY)
clap_add_test(compile_fail_enum compile/fail_enum.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias \"same\": Choice::First conflicts with Choice::Second")
clap_add_test(compile_fail_enum_4 compile/fail_enum_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias \"same\": Choice::First conflicts with Choice::Second")
clap_add_test(compile_fail_enum_5 compile/fail_enum_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias \"some-value\": Choice::SomeValue conflicts with Choice::AnotherValue")
clap_add_test(compile_fail_enum_6 compile/fail_enum_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate enum alias \"some-value\": Choice::SomeValue conflicts with Choice::some_value")
clap_add_test(compile_fail_enum_2 compile/fail_enum_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias \"text\" on Choice::First")
clap_add_test(compile_fail_enum_3 compile/fail_enum_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias \"first\" on Choice::First")
clap_add_test(compile_enum_flags_name compile/fail_enum_flags_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid long name \"application/json\" on args.output (generated from format::json by enum_flags)")
clap_add_test(compile_enum_flags_collision compile/fail_enum_flags_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --pdf: child.output (generated from format::pdf by enum_flags) conflicts with child.output (explicit long_arg)")
clap_add_test(compile_enum_flags_label compile/fail_enum_flags_label.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: value_name requires input consumption on args.output")
clap_add_test(compile_enum_flags_receiver compile/fail_enum_flags_receiver.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: enum_flags requires a nonempty enum on args.output")

# Annotation declarations and flattening
clap_add_test(compile_fail_singleton compile/fail_singleton.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate singleton annotation description on Bad.value")
clap_add_test(compile_fail_annotation_factory compile/fail_annotation_factory.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: annotation factory must be called: description on Bad.value")
clap_add_test(compile_help_heading_factory compile/fail_help_heading_factory.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: annotation factory must be called: help_heading on args.value")
clap_add_test(compile_help_heading_noexcept compile/fail_help_heading_noexcept.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: annotation is not applicable to this declaration")
clap_add_test(compile_flatten_noexcept_child compile/fail_flatten_noexcept_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver const char* on invalid.value: missing or invalid clap::scanner<const char*>")
clap_add_test(compile_flatten_collision compile/fail_flatten_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --no-color: args.nested.color (generated from --color by negative_names) conflicts with args.other (explicit long_arg)")

# Member types and validation during noexcept inspection
clap_add_test(compile_fail_member compile/fail_member.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type on Bad.value (const int): const-qualified field")
clap_add_test(compile_fail_member_2 compile/fail_member_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type on Bad.value (int&): reference")
clap_add_test(compile_fail_member_3 compile/fail_member_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type on Bad.value (volatile int): volatile-qualified field")
clap_add_test(compile_fail_member_4 compile/fail_member_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported instance member on Bad.value (unsigned int): bit-field")
clap_add_test(compile_fail_member_5 compile/fail_member_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported member type on Bad.value (int [2]): C array")
clap_add_test(compile_fail_unselected_child compile/fail_unselected_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver const char* on Bad.value: missing or invalid clap::scanner<const char*>")
clap_add_test(compile_fail_unselected_child_2 compile/fail_unselected_child_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver std::vector<std::optional<int> > on Bad.values: nested wrappers are not supported")
clap_add_test(compile_nothrow compile/accept_nothrow.cpp COMPILE_ONLY)
clap_add_test(compile_noexcept_schema compile/fail_noexcept_schema.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --same: Bad.first (explicit long_arg) conflicts with Bad.second (explicit long_arg)")
clap_add_test(compile_noexcept_child compile/fail_noexcept_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver const char* on Bad.value: missing or invalid clap::scanner<const char*>")
clap_add_test(compile_scanner_noexcept_child compile/fail_scanner_noexcept_child.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: unsupported value receiver value on bad.input: missing or invalid clap::scanner<value>")

# Constant actions, counters, and repetition
clap_add_test(compile_accept_constant compile/accept_constant.cpp COMPILE_ONLY)
clap_add_test(compile_fail_constant_view compile/fail_constant_view.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: incompatible constant for \"-s\" on args.output: std::string_view is not implicitly convertible to std::string")
clap_add_test(compile_fail_counter compile/fail_counter.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter on Bad.value: count requires an integral type other than bool or a character type")
clap_add_test(compile_fail_counter_5 compile/fail_counter_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter on Bad.verbosity: count requires an integral type other than bool or a character type")
clap_add_test(compile_fail_counter_2 compile/fail_counter_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter on Bad.verbosity: count requires a scalar field")
clap_add_test(compile_fail_counter_3 compile/fail_counter_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter on Bad.verbosity: count requires a scalar field")
clap_add_test(compile_fail_counter_4 compile/fail_counter_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid counter on Bad.verbosity: count requires short_arg or long_arg")
clap_add_test(compile_fail_policy compile/fail_policy.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable on Bad.value")
clap_add_test(compile_fail_policy_2 compile/fail_policy_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable")
clap_add_test(compile_fail_policy_3 compile/fail_policy_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: repetition override is not applicable")

# Option namespaces and alias collisions
clap_add_test(compile_action_namespaces_1 compile/accept_action_namespaces_1.cpp COMPILE_ONLY)
clap_add_test(compile_fail_duplicate compile/fail_duplicate.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --value: Bad.value (inferred long_arg) conflicts with Bad.value (explicit long_arg)")
clap_add_test(compile_fail_duplicate_2 compile/fail_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --no-colour: Bad.color (generated from --colour by negative_names) conflicts with Bad.disable_color (explicit long_arg)")
clap_add_test(compile_fail_duplicate_3 compile/fail_duplicate_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --output: Bad.first (explicit long_arg) conflicts with Bad.second (explicit long_arg)")
clap_add_test(compile_fail_duplicate_4 compile/fail_duplicate_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --output-file: Bad.outputFile (inferred long_arg) conflicts with Bad.output_file (inferred long_arg)")
clap_add_test(compile_fail_duplicate_5 compile/fail_duplicate_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --retry-count: Bad.retryCount (inferred long_arg) conflicts with Bad.retries (explicit long_arg)")
clap_add_test(compile_fail_duplicate_6 compile/fail_duplicate_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --level: Bad.value (explicit long_arg) conflicts with Bad.value (explicit long_arg)")
clap_add_test(compile_fail_duplicate_7 compile/fail_duplicate_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -q: Bad.verbosity (explicit short_arg) conflicts with Bad.color (explicit short_arg)")
clap_add_test(compile_fail_duplicate_8 compile/fail_duplicate_8.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -i: Bad.include (inferred short_arg) conflicts with Bad.iterations (inferred short_arg)")
clap_add_test(compile_fail_duplicate_9 compile/fail_duplicate_9.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -o: Bad.output (inferred short_arg) conflicts with Bad.offset (explicit short_arg)")
clap_add_test(compile_fail_duplicate_10 compile/fail_duplicate_10.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -v: Bad.verbosity (explicit short_arg) conflicts with Bad.verbosity (explicit short_arg)")
clap_add_test(compile_fail_duplicate_11 compile/fail_duplicate_11.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -v: Bad.verbose (inferred short_arg) conflicts with Bad.verbose (explicit short_arg)")
clap_add_test(compile_fail_counter_alias_1 compile/fail_counter_alias_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --debug: Bad.verbosity (explicit long_arg) conflicts with Bad.log_file (explicit long_arg)")
clap_add_test(compile_fail_counter_alias_2 compile/fail_counter_alias_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -d: Bad.verbosity (explicit short_arg) conflicts with Bad.depth (inferred short_arg)")
clap_add_test(compile_fail_enum_action_1 compile/fail_enum_action_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --json: Bad.format (explicit long_arg) conflicts with Bad.json (inferred long_arg)")
clap_add_test(compile_fail_enum_action_2 compile/fail_enum_action_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -J: Bad.format (explicit short_arg) conflicts with Bad.files (explicit short_arg)")
clap_add_test(compile_fail_enum_action_3 compile/fail_enum_action_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --debug: Bad.verbosity (explicit long_arg) conflicts with Bad.format (explicit long_arg)")
clap_add_test(compile_fail_enum_action_4 compile/fail_enum_action_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -D: Bad.verbosity (explicit short_arg) conflicts with Bad.format (explicit short_arg)")

# Command names and aliases
clap_add_test(compile_command_names_1 compile/accept_command_names_1.cpp COMPILE_ONLY)
clap_add_test(compile_command_names_2 compile/accept_command_names_2.cpp COMPILE_ONLY)
clap_add_test(compile_fail_command_name compile/fail_command_name.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: invalid command name \"not/a/command\" on Bad")
clap_add_test(compile_fail_command_duplicate_1 compile/fail_command_duplicate_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"remove\": Run (alternative 1) conflicts with Remove (alternative 2)")
clap_add_test(compile_fail_command_duplicate_2 compile/fail_command_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"remove-file\": RemoveFile (alternative 0) conflicts with Remove_File (alternative 1)")
clap_add_test(compile_fail_command_duplicate_3 compile/fail_command_duplicate_3.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias \"run\" on Run")
clap_add_test(compile_fail_command_duplicate_4 compile/fail_command_duplicate_4.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate text alias \"run\" on Run")
clap_add_test(compile_fail_command_duplicate_5 compile/fail_command_duplicate_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"run\": Run (alternative 0) conflicts with Run (alternative 1)")
clap_add_test(compile_fail_command_duplicate_6 compile/fail_command_duplicate_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"run\": Run (alternative 1) conflicts with Run (alternative 2)")
clap_add_test(compile_fail_command_duplicate_7 compile/fail_command_duplicate_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"remove\": Run (alternative 1) conflicts with Remove (alternative 2)")

# Built-in help option and command names
clap_add_test(compile_builtin_names_1 compile/accept_builtin_names_1.cpp COMPILE_ONLY)
clap_add_test(compile_builtin_names_2 compile/accept_builtin_names_2.cpp COMPILE_ONLY)
clap_add_test(compile_fail_builtin_empty compile/fail_builtin_empty.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: enabled built-in requires names in settings::help_names")
clap_add_test(compile_fail_builtin_implicit compile/fail_builtin_implicit.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: built-in names require explicit names without actions in settings::help_names")
clap_add_test(compile_fail_builtin_action compile/fail_builtin_action.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: built-in names require explicit names without actions in settings::help_names")
clap_add_test(compile_fail_builtin_duplicate_1 compile/fail_builtin_duplicate_1.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -H: built-in help (settings::help_names[0]) conflicts with built-in help (settings::help_names[1])")
clap_add_test(compile_fail_builtin_duplicate_2 compile/fail_builtin_duplicate_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --usage: built-in help (settings::help_names[0]) conflicts with built-in help (settings::help_names[1])")
clap_add_test(compile_fail_builtin_collision compile/fail_builtin_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --help: Bad.help (inferred long_arg) conflicts with built-in help (settings::help_names[1])")
clap_add_test(compile_fail_builtin_collision_2 compile/fail_builtin_collision_2.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -V: Bad.Verbosity (inferred short_arg) conflicts with built-in help (settings::help_names[0])")
clap_add_test(compile_fail_builtin_collision_5 compile/fail_builtin_collision_5.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name -D: Args.verbosity (explicit short_arg) conflicts with built-in help (settings::help_names[0])")
clap_add_test(compile_fail_builtin_collision_6 compile/fail_builtin_collision_6.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --json: Args.format (explicit long_arg) conflicts with built-in help (settings::help_names[0])")
clap_add_test(compile_fail_builtin_collision_7 compile/fail_builtin_collision_7.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate option name --no-color: Args.color (generated from --color by negative_names) conflicts with built-in help (settings::help_names[0])")
clap_add_test(compile_help_command_collision compile/fail_help_command_collision.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"help\": built-in help conflicts with Help")
clap_add_test(compile_help_command_alias compile/fail_help_command_alias.cpp COMPILE_ONLY
    EXPECT_FAILURE DIAGNOSTIC "clap: duplicate command alias \"help\": built-in help conflicts with Run")
