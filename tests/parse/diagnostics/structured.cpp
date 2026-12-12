#include <clap/parse.h>

#include "../support.hpp"

#include <limits>
#include <type_traits>

namespace custom_scan {
struct octet {
    unsigned value;
    static inline const char *message = "IP octet is greater than 255";
    bool operator==(const octet &) const = default;
};
} // namespace custom_scan

template <>
struct clap::scanner<custom_scan::octet> {
    static std::expected<custom_scan::octet, clap::scan_error> scan(std::string_view text) noexcept {
        auto value = clap::scanner<unsigned>::scan(text);
        if (!value)
            return std::unexpected(value.error());
        if (*value > 255)
            return std::unexpected(
                clap::scan_error{clap::scan_error::value_positive_overflow, custom_scan::octet::message});
        return custom_scan::octet{*value};
    }
};

namespace {
struct Empty {};

struct Named {
    [[ = clap::long_arg, = clap::short_arg('v'), = clap::on_repeat(clap::repeat_policy::error) ]] int value;
};

struct Positional {
    int value;
};

struct Flag {
    [[= clap::long_arg]] bool flag;
};

struct Counter {
    [[ = clap::long_arg, = clap::count, = clap::long_arg("max", std::numeric_limits<unsigned>::max()) ]] unsigned count;
};

struct Child {};

struct Commands {
    [[= clap::subcommand]] std::variant<Child> command;
};

struct Address {
    [[= clap::long_arg]] custom_scan::octet value;
};

template <typename Args>
void diagnostic(std::initializer_list<std::string_view> command, clap::parse_errc code,
                std::optional<std::size_t> index, std::string_view message) {
    parse_test::argv_input input(command);
    auto argv_result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE_FALSE(argv_result);
    CHECK(argv_result.error().code == code);
    CHECK(argv_result.error().argument_index == index);
    CHECK(argv_result.error().to_string() == message);
    if (code == clap::parse_errc::invalid_value && argv_result.error().reason != "Counter overflow")
        REQUIRE(argv_result.error().cause);
    else
        CHECK_FALSE(argv_result.error().cause);
}

template <typename Args>
void missing_requirement(std::initializer_list<std::string_view> command, std::string_view context,
                         std::string_view reason) {
    parse_test::argv_input input(command);
    INFO("argv: " << Catch::StringMaker<std::vector<std::string>>::convert(input.storage));
    const auto result = clap::parse<Args>(input.argc(), input.argv());
    REQUIRE_FALSE(result);
    CHECK(result.error().code == clap::parse_errc::missing_required_argument);
    CHECK(result.error().context == context);
    CHECK(result.error().reason == reason);
    CHECK_FALSE(result.error().argument_index);
    CHECK_FALSE(result.error().cause);
}
} // namespace

TEST_CASE("structured diagnostics preserve exact option messages", "[parse][errors]") {
    diagnostic<Empty>({"app", "--unknown"}, clap::parse_errc::unknown_option, 1, "Unknown option: --unknown");
    diagnostic<Empty>({"app", "-z"}, clap::parse_errc::unknown_option, 1, "Unknown option in: -z");
    diagnostic<Named>({"app", "--value"}, clap::parse_errc::missing_value, 1, "Missing value: value");
    diagnostic<Named>({"app", "-v"}, clap::parse_errc::missing_value, 1, "Missing value: v");
    diagnostic<Flag>({"app", "--flag=false"}, clap::parse_errc::unexpected_value, 1, "Unexpected value: flag");
    diagnostic<Named>({"app", "--value=bad"}, clap::parse_errc::invalid_value, 1, "Invalid value: value");
    diagnostic<Named>({"app", "-v", "bad"}, clap::parse_errc::invalid_value, 2, "Invalid value: v");
    diagnostic<Named>({"app", "--value", "1", "--value", "2"}, clap::parse_errc::repeated_argument, 3,
                      "Repeated argument: value");
    diagnostic<Counter>({"app", "--max", "--count"}, clap::parse_errc::invalid_value, 2, "Counter overflow: count");
    diagnostic<Address>({"app", "--value=300"}, clap::parse_errc::invalid_value, 1,
                        "IP octet is greater than 255: value");
    diagnostic<Address>({"app", "--value", "300", "--value", "1", "--help"}, clap::parse_errc::invalid_value, 2,
                        "IP octet is greater than 255: value");
    parse_test::inspect<Address>({"app", "--value", "255"},
                                 [](const auto &actual) { CHECK(actual.value.value == 255); });
}

TEST_CASE("structured diagnostics preserve exact positional and command messages", "[parse][errors]") {
    diagnostic<Empty>({"app", "extra"}, clap::parse_errc::unexpected_argument, 1, "Unexpected argument: extra");
    diagnostic<Empty>({"app", ""}, clap::parse_errc::unexpected_argument, 1, "Unexpected argument: ");
    diagnostic<Positional>({"app", "bad"}, clap::parse_errc::invalid_value, 1, "Invalid value: value");
    diagnostic<Commands>({"app", "unknown"}, clap::parse_errc::unknown_command, 1, "Unknown command: unknown");
    diagnostic<Commands>({"app", "--", "child"}, clap::parse_errc::unexpected_argument, 2,
                         "Command recognition disabled: child");
    diagnostic<Named>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                      "Missing required argument: value (--value)");
    diagnostic<Positional>({"app"}, clap::parse_errc::missing_required_argument, std::nullopt,
                           "Missing required argument: value");
    diagnostic<Commands>({"app"}, clap::parse_errc::missing_command, std::nullopt,
                         "Missing required argument: command");
    diagnostic<Empty>({"app", "--help=value"}, clap::parse_errc::unexpected_value, 1, "Unexpected value: --help=value");
}

TEST_CASE("pending positionals retain their original diagnostic when committed", "[parse][errors][collection]") {
    struct Octets {
        std::vector<custom_scan::octet> values;
        [[= clap::long_arg]] int port;
        custom_scan::octet last;
    };
    diagnostic<Octets>({"app", "300", "--port", "bad"}, clap::parse_errc::invalid_value, 3, "Invalid value: port");
    diagnostic<Octets>({"app", "300", "--port", "1", "2", "--help"}, clap::parse_errc::invalid_value, 1,
                       "IP octet is greater than 255: values");
    diagnostic<Octets>({"app", "1,300", "--help"}, clap::parse_errc::invalid_value, 1,
                       "IP octet is greater than 255: values");
    diagnostic<Octets>({"app", "300"}, clap::parse_errc::invalid_value, 1, "IP octet is greater than 255: last");
    diagnostic<Octets>({"app", "1", "300", "--port", "80", "2"}, clap::parse_errc::invalid_value, 2,
                       "IP octet is greater than 255: values");
    diagnostic<Octets>({"app", "1", "--port", "80", "2", "300"}, clap::parse_errc::invalid_value, 5,
                       "IP octet is greater than 255: last");
    diagnostic<Octets>({"app", "1", "--port", "80", "2,3,300", "4"}, clap::parse_errc::invalid_value, 4,
                       "IP octet is greater than 255: values");
}

TEST_CASE("minimum sources and missing destination have distinct diagnostics", "[parse][errors][min_items]") {
    struct Copy {
        [[= clap::min_items(1)]] std::vector<std::string> sources;
        std::string destination;
    };
    missing_requirement<Copy>({"app"}, "sources", "Expected at least 1 item");
    missing_requirement<Copy>({"app", "file"}, "destination", "Missing required argument");
    missing_requirement<Copy>({"app", "a,b"}, "destination", "Missing required argument");

    struct Pair {
        [[= clap::min_items(2)]] std::vector<std::string> sources = {"default", "other"};
        std::string destination;
    };
    missing_requirement<Pair>({"app"}, "sources", "Expected at least 2 items");
    missing_requirement<Pair>({"app", "a"}, "sources", "Expected at least 2 items");
    missing_requirement<Pair>({"app", "a", "b"}, "destination", "Missing required argument");
    missing_requirement<Pair>({"app", "a,b"}, "destination", "Missing required argument");
}

TEST_CASE("optional and defaulted prefixes keep their operands before a minimum vector", "[parse][errors][min_items]") {
    struct Optional {
        std::optional<std::string> prefix;
        [[= clap::min_items(1)]] std::vector<std::string> values;
        bool operator==(const Optional &) const = default;
    };
    missing_requirement<Optional>({"app"}, "values", "Expected at least 1 item");
    missing_requirement<Optional>({"app", "p"}, "values", "Expected at least 1 item");
    parse_test::success(Optional{"p", {"v"}}, {"app", "p", "v"});

    struct Defaulted {
        std::string prefix = "default";
        [[= clap::min_items(1)]] std::vector<std::string> values = {"initializer"};
        bool operator==(const Defaulted &) const = default;
    };
    missing_requirement<Defaulted>({"app"}, "values", "Expected at least 1 item");
    missing_requirement<Defaulted>({"app", "p"}, "values", "Expected at least 1 item");
    parse_test::success(Defaulted{"p", {"v"}}, {"app", "p", "v"});
}

TEST_CASE("minimum vector conversion errors retain their scanner cause and token", "[parse][errors][min_items]") {
    struct Octets {
        [[= clap::min_items(2)]] std::vector<custom_scan::octet> values;
        [[= clap::long_arg]] int port = 0;
        custom_scan::octet last;
    };
    for (auto command : {std::initializer_list<std::string_view>{"app", "--port", "80", "1,300", "--help"},
                         {"app", "1,2", "3", "300", "4", "--version"}}) {
        parse_test::argv_input input(command);
        const auto result = clap::parse<Octets, clap::settings{.version = "v1"}>(input.argc(), input.argv());
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::invalid_value);
        CHECK(result.error().argument_index == 3);
        CHECK(result.error().context == "values");
        CHECK(result.error().reason == "IP octet is greater than 255");
        REQUIRE(result.error().cause);
        CHECK(result.error().cause->code() == clap::scan_error::value_positive_overflow);
    }
}

TEST_CASE("later suffix errors identify the receiving field and original token", "[parse][errors][collection]") {
    struct octets {
        std::vector<custom_scan::octet> values;
        custom_scan::octet first;
        [[= clap::long_arg]] int port;
        custom_scan::octet second;
        custom_scan::octet last;
    };
    diagnostic<octets>({"app", "10", "1", "--port", "80", "300", "3"}, clap::parse_errc::invalid_value, 5,
                       "IP octet is greater than 255: second");
    diagnostic<octets>({"app", "10", "1", "2", "--port", "80", "300"}, clap::parse_errc::invalid_value, 6,
                       "IP octet is greater than 255: last");
}

TEST_CASE("split elements use custom scanners and preserve the first failure", "[parse][errors][delimiter]") {
    struct AddressList {
        [[ = clap::long_arg, = clap::short_arg('v') ]] std::vector<custom_scan::octet> values;
        bool operator==(const AddressList &) const = default;
    };
    parse_test::success(AddressList{{{1}, {255}, {3}}}, {"app", "--values=1,255", "-v3"});
    diagnostic<AddressList>({"app", "--values", "1,300,bad", "--help"}, clap::parse_errc::invalid_value, 2,
                            "IP octet is greater than 255: values");
    diagnostic<AddressList>({"app", "-v1,300,bad"}, clap::parse_errc::invalid_value, 1,
                            "IP octet is greater than 255: v");
    const char *tokens[]{"app", "--values=1,300,bad"};
    const auto result = clap::parse<AddressList>(2, tokens);
    REQUIRE_FALSE(result);
    CHECK(result.error().argument_index == 1);
    CHECK(result.error().context == "values");
    REQUIRE(result.error().cause);
    CHECK(result.error().cause->code() == clap::scan_error::value_positive_overflow);
    CHECK(result.error().cause->msg() == custom_scan::octet::message);
}

TEST_CASE("child remainders use custom scanners and preserve the first failure", "[parse][errors][remainder]") {
    struct Child {
        unsigned prefix;
        [[= clap::remainder]] std::vector<custom_scan::octet> values = {{99}};
    };
    struct Root {
        [[= clap::subcommand]] std::variant<std::monostate, Child> command;
    };
    parse_test::inspect<Root>({"app", "child", "7"},
                              [](const auto &actual) { CHECK(std::get<Child>(actual.command).values.empty()); });
    parse_test::inspect<Root>({"app", "child", "7", "1", "255"}, [](const auto &actual) {
        CHECK(std::get<Child>(actual.command).values == std::vector<custom_scan::octet>{{1}, {255}});
    });
    diagnostic<Root>({"app", "child", "7", "1", "300", "--help"}, clap::parse_errc::invalid_value, 4,
                     "IP octet is greater than 255: values");
    const char *tokens[]{"app", "child", "7", "300", "1"};
    const auto result = clap::parse<Root>(5, tokens);
    REQUIRE_FALSE(result);
    CHECK(result.error().argument_index == 3);
    CHECK(result.error().context == "values");
    REQUIRE(result.error().cause);
    CHECK(result.error().cause->code() == clap::scan_error::value_positive_overflow);
    CHECK(result.error().cause->msg() == custom_scan::octet::message);
}

TEST_CASE("structured errors expose nonthrowing metadata and defer formatting", "[parse][errors]") {
    STATIC_REQUIRE(std::is_aggregate_v<clap::parse_error>);
    STATIC_REQUIRE(std::is_trivially_copyable_v<clap::parse_error>);
    STATIC_REQUIRE(std::is_nothrow_move_constructible_v<clap::parse_error>);
    STATIC_REQUIRE(noexcept(clap::detail::input_error(clap::parse_errc::invalid_value, "", "", std::nullopt)));
    STATIC_REQUIRE_FALSE(noexcept(std::declval<const clap::parse_error &>().to_string()));
    constexpr clap::scan_error error{clap::scan_error::invalid_scanned_value, "message"};
    STATIC_REQUIRE(error.code() == clap::scan_error::invalid_scanned_value);
    STATIC_REQUIRE(std::string_view{error.msg()} == "message");
    STATIC_REQUIRE(std::is_trivially_copyable_v<clap::scan_error>);
    STATIC_REQUIRE(noexcept(clap::scan_error{clap::scan_error::invalid_scanned_value, ""}));
    STATIC_REQUIRE(noexcept(error.code()));
    STATIC_REQUIRE(noexcept(error.msg()));
    char message[] = "caller-owned message";
    for (const auto code :
         {clap::scan_error::end_of_input, clap::scan_error::invalid_scanned_value, clap::scan_error::invalid_literal,
          clap::scan_error::invalid_fill, clap::scan_error::length_too_short, clap::scan_error::value_positive_overflow,
          clap::scan_error::value_negative_overflow, clap::scan_error::value_positive_underflow,
          clap::scan_error::value_negative_underflow}) {
        const clap::scan_error borrowed{code, message};
        CHECK(borrowed.code() == code);
        CHECK(borrowed.msg() == message);
    }
    const char *tokens[]{"app", "--value=bad"};
    auto result = clap::parse<Named>(2, tokens);
    REQUIRE_FALSE(result);
    CHECK(result.error().reason == "Invalid value");
    CHECK(result.error().context == "value");
    CHECK(result.error().argument_index == 1);
    CHECK(result.error().to_string() == "Invalid value: value");
    REQUIRE(result.error().cause);
    CHECK(result.error().cause->code() == clap::scan_error::invalid_scanned_value);

    custom_scan::octet::message = message;
    const char *custom_tokens[]{"app", "--value=300"};
    auto custom_result = clap::parse<Address>(2, custom_tokens);
    custom_scan::octet::message = "IP octet is greater than 255";
    REQUIRE_FALSE(custom_result);
    REQUIRE(custom_result.error().cause);
    CHECK(custom_result.error().cause->msg() == message);
    CHECK(custom_result.error().reason.data() == message);
    CHECK(custom_result.error().cause->code() == clap::scan_error::value_positive_overflow);
    CHECK(custom_result.error().to_string() == "caller-owned message: value");
}

TEST_CASE("static diagnostic context survives input destruction", "[parse][errors]") {
    auto result = [] {
        parse_test::argv_input input{"app", "--value", "invalid"};
        return clap::parse<Named>(input.argc(), input.argv());
    }();
    REQUIRE_FALSE(result);
    CHECK(result.error().reason == "Invalid value");
    CHECK(result.error().context == "value");
    CHECK(result.error().to_string() == "Invalid value: value");
}

TEST_CASE("borrowed diagnostics retain bytes independently of the input pointer array", "[parse][errors]") {
    const std::string token = "--unknown-" + std::string(512, 'x');
    auto result = [&] {
        const char *tokens[]{"app", token.c_str()};
        return clap::parse<Empty>(2, tokens);
    }();
    REQUIRE_FALSE(result);
    CHECK(result.error().context.data() == token.data());
    CHECK(result.error().context.size() == token.size());
    const auto copy = result.error();
    const auto moved = std::move(result.error());
    CHECK(copy.context.data() == token.data());
    CHECK(moved.context.data() == token.data());
    CHECK(copy.to_string() == "Unknown option: " + token);
    CHECK(moved.to_string() == copy.to_string());
}
