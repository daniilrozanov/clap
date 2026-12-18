set(clap_example_names
    01_basic
    02_aliases
    03_files
    04_build_options
    05_commands
    06_help_and_version
    07_git
    08_docker
    09_mv
    10_ssh)

set(clap_example_targets)
foreach(example IN LISTS clap_example_names)
    add_executable(clap_example_${example} "${example}.cpp")
    target_link_libraries(clap_example_${example} PRIVATE Clap::clap)
    set_target_properties(clap_example_${example} PROPERTIES OUTPUT_NAME "${example}")
    list(APPEND clap_example_targets clap_example_${example})
endforeach()

# Build every example without also building tests or other project targets.
add_custom_target(clap_examples DEPENDS ${clap_example_targets})
