set(clap_example_names
    01_basic
    02_aliases
    03_files
    04_build_options
    05_commands
    06_help_and_version
    07_git
    08_docker)

set(clap_example_targets)
foreach(example IN LISTS clap_example_names)
    add_executable(clap_example_${example} "${example}.cpp")
    target_link_libraries(clap_example_${example} PRIVATE Clap::clap)
    set_target_properties(clap_example_${example} PROPERTIES OUTPUT_NAME "${example}")
    list(APPEND clap_example_targets clap_example_${example})
endforeach()

# Build every example without also building tests or other project targets.
add_custom_target(clap_examples DEPENDS ${clap_example_targets})

if(NOT CLAP_BUILD_TESTS)
    return()
endif()

# Check the actual executables, including stdout, stderr, and exit status.
function(clap_example_check name example exit_code pattern)
    add_test(NAME "examples::${name}"
        COMMAND "${CMAKE_COMMAND}"
            "-DEXAMPLE=$<TARGET_FILE:clap_example_${example}>"
            "-DEXPECTED_EXIT=${exit_code}"
            "-DEXPECTED_OUTPUT=${pattern}"
            "-DARGUMENTS=${ARGN}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check.cmake")
endfunction()

clap_example_check(basic_defaults 01_basic 0
    "Basic .*\\.input = \"input.txt\".*\\.jobs = 4.*\\.format = Format::Text.*\\.output = nullopt"
    input.txt)
clap_example_check(basic_values 01_basic 0
    "\\.offset = -3.*\\.ratio = 1.5.*\\.delimiter = ':'.*\\.format = Format::Json.*\\.dryRun = true.*\\.verbose = 2.*\\.output = \"report.txt\""
    input.txt -j 8 --offset=-3 -r1.5 -d : --format Json -nvvo report.txt)
clap_example_check(basic_error 01_basic 2
    "error = parse_error .*parse_errc::invalid_value.*\\.argument_index = 3"
    input.txt --jobs invalid)
clap_example_check(basic_help 01_basic 0 "^Usage: basic" --help)

clap_example_check(aliases_values 02_aliases 0
    "\\.format = Format::Json.*\\.output = \"-\".*\\.verbose = 2"
    --mode application/json --stdout --debug -v --quiet -vv)
clap_example_check(aliases_actions 02_aliases 0
    "\\.format = Format::Yaml.*\\.jobs = 1.*\\.ratio = 0.5.*\\.color = false.*\\.cache = false"
    -J --yaml --serial --half --tab --disable-color --no-cache)
clap_example_check(aliases_optional_constants 02_aliases 0
    "\\.limit = 0.*\\.log = \"stderr\".*\\.fallback = Format::Json"
    --unlimited --log-stderr --fallback-json)
clap_example_check(aliases_error 02_aliases 2 "parse_errc::unexpected_value" --json=false)

clap_example_check(files_defaults 03_files 0 "\\.files = \\[\"README.md\"\\]" out)
clap_example_check(files_values 03_files 0
    "\\.dryRun = true.*\\.files = \\[\"first.txt\", \"second.txt\"\\]"
    out first.txt --dry-run second.txt)
clap_example_check(files_separator 03_files 0 "\\.files = \\[\"--help\", \"-draft.txt\"\\]"
    out -- --help -draft.txt)
clap_example_check(files_error 03_files 2 "parse_errc::missing_required_argument")

clap_example_check(build_defaults 04_build_options 0 "\\.include = \\[\"system\"\\]" main.cpp)
clap_example_check(build_collections 04_build_options 0
    "\\.include = \\[\"include\", \"vendor\"\\].*\\.define = \\[\"DEBUG=1\", \"TRACE\"\\].*\\.warning = \\[Warning::All, Warning::Extra\\].*\\.priority = \\[-2, 5\\].*\\.jobs = 8"
    main.cpp -Iinclude --include vendor -DDEBUG=1 --define TRACE -W all --warning extra
    --priority -2 --priority 5 -j2 --jobs 8)
clap_example_check(build_repeat_error 04_build_options 2 "parse_errc::repeated_argument"
    main.cpp -o first.o --output second.o)
clap_example_check(build_one_value 04_build_options 2 "parse_errc::unexpected_argument"
    main.cpp --include a b)

clap_example_check(commands_add 05_commands 0
    "\\.workspace = \"work\".*\\.command = Add .*\\.title = \"Write examples\".*\\.priority = 2"
    work add "Write examples" 2)
clap_example_check(commands_list 05_commands 0
    "\\.verbose = true.*\\.command = List .*\\.all = true" --verbose work list --all)
clap_example_check(commands_alias 05_commands 0 "\\.command = Remove .*\\.id = 42" work rm 42)
clap_example_check(commands_required 05_commands 2 "parse_errc::missing_command" work)
clap_example_check(commands_scope 05_commands 2 "parse_errc::unknown_option"
    work list --verbose)

clap_example_check(custom_help_short 06_help_and_version 0 "^Usage: help-and-version" -H)
clap_example_check(custom_help_long 06_help_and_version 0 "^Usage: help-and-version" --usage)
clap_example_check(custom_child_help 06_help_and_version 0
    "^Usage: help-and-version export.*FORMAT.*Machine-readable JSON" write --usage)
clap_example_check(custom_version_short 06_help_and_version 0
    "^clap help/version example 1.0\n$" -V)
clap_example_check(custom_version_long 06_help_and_version 0
    "^clap help/version example 1.0\n$" --about)
clap_example_check(custom_values 06_help_and_version 0
    "\\.command = Export .*\\.input = \"input.txt\".*\\.format = Format::Json"
    write input.txt --format json)
clap_example_check(help_first 06_help_and_version 0 "^Usage: help-and-version" --usage --unknown)
clap_example_check(error_first 06_help_and_version 2 "parse_errc::unknown_option" --unknown --usage)
clap_example_check(custom_help_replaces_short 06_help_and_version 2 "parse_errc::unknown_option" -h)
clap_example_check(child_has_no_version 06_help_and_version 2 "parse_errc::unknown_option"
    export --about)

foreach(example IN ITEMS 02_aliases 03_files 04_build_options 05_commands)
    clap_example_check(${example}_no_version ${example} 2 "parse_errc::unknown_option" --version)
endforeach()

clap_example_check(git_status 07_git 0
    "\\.directories = \\[\"repo\"\\].*\\.config = \\[\"color.ui=never\"\\].*\\.command = Status .*\\.shortFormat = true.*\\.branch = true"
    -C repo -c color.ui=never status -sb)
clap_example_check(git_add 07_git 0
    "\\.command = Add .*\\.dryRun = true.*\\.force = true.*\\.pathspec = \\[\"--draft.txt\"\\]"
    add -n --force -- --draft.txt)
clap_example_check(git_commit 07_git 0
    "\\.command = Commit .*\\.all = true.*\\.message = \\[\"Add examples\", \"Document each feature.\"\\].*\\.amend = true.*\\.verbose = 2"
    commit -am "Add examples" -m "Document each feature." --amend -vv)
clap_example_check(git_remote_optional 07_git 0
    "\\.command = Remote .*\\.verbose = true.*\\.command = monostate" remote -v)
clap_example_check(git_remote_add 07_git 0
    "\\.fetch = true.*\\.branches = \\[\"main\", \"next\"\\].*\\.tags = false.*\\.name = \"origin\""
    remote add --fetch -t main --track next --no-tags origin https://example.com/repo.git)
clap_example_check(git_remote_alias 07_git 0 "\\.command = Remove .*\\.name = \"origin\""
    remote rm origin)
clap_example_check(git_root_version 07_git 0 "^clap Git CLI example \\(not Git\\)\n$" -v)
clap_example_check(git_child_verbosity 07_git 0 "\\.command = Status .*\\.verbose = 2" status -vv)
clap_example_check(git_nested_help 07_git 0 "^Usage: git remote remove" remote rm -h)
clap_example_check(git_scope_error 07_git 2 "parse_errc::unknown_option" status -C repo)

clap_example_check(docker_ps 08_docker 0
    "\\.command = Ps .*\\.all = true.*\\.quiet = true.*\\.filter = \\[\"status=exited\"\\].*\\.last = -1"
    ps -aq --filter status=exited)
clap_example_check(docker_build 08_docker 0
    "\\.tag = \\[\"demo:latest\", \"demo:v1\"\\].*\\.buildArg = \\[\"MODE=release\"\\].*\\.context = \".\""
    build -t demo:latest -t demo:v1 --build-arg MODE=release .)
clap_example_check(docker_run 08_docker 0
    "\\.interactive = true.*\\.tty = true.*\\.remove = true.*\\.hostname = \"demo\".*\\.environment = \\[\"MODE=test\"\\].*\\.publish = \\[\"8080:80\"\\].*\\.pull = PullPolicy::Never.*\\.image = \"alpine\".*\\.command = \\[\"sh\", \"-c\", \"echo hi\"\\]"
    run --rm -it -h demo -e MODE=test -p 8080:80 --pull never alpine sh -c "echo hi")
clap_example_check(docker_raw_help 08_docker 0
    "\\.image = \"alpine\".*\\.command = \\[\"--help\"\\]" run alpine --help)
clap_example_check(docker_raw_separator 08_docker 0
    "\\.command = \\[\"--\", \"echo\", \"--help\"\\]" run alpine -- echo --help)
clap_example_check(docker_help 08_docker 0 "^Usage: docker run" run --help)
clap_example_check(docker_hostname_value 08_docker 2 "parse_errc::missing_value" run -h)
clap_example_check(docker_build_no_cache 08_docker 0 "\\.noCache = true" build --no-cache .)
clap_example_check(docker_version 08_docker 0 "^clap Docker CLI example \\(not Docker\\)\n$" -v)
