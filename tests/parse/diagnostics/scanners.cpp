#include "support.hpp"

#include <expected>
#include <utility>

namespace {
struct octet {
    unsigned value;
    static inline unsigned calls = 0;
    static inline const char *message = "IP octet is greater than 255";
    bool operator==(const octet &) const = default;
};
} // namespace

template <>
struct clap::scanner<octet> {
    static std::expected<octet, clap::scan_error> scan(std::string_view text) noexcept {
        ++octet::calls;
        auto value = clap::scanner<unsigned>::scan(text);
        if (!value)
            return std::unexpected(value.error());
        if (*value > 255)
            return std::unexpected(clap::scan_error{clap::scan_error::value_positive_overflow, octet::message});
        return octet{*value};
    }
};

namespace diagnostic_test {
template <typename Args>
static std::string overflow(std::initializer_list<std::string_view> args, std::string_view subject, std::size_t index,
                            std::size_t offset = 0) {
    const clap::scan_error cause{clap::scan_error::value_positive_overflow, octet::message};
    return diagnostic<Args>(args, rejected(at(index, args.begin()[index], offset, 3), cause),
                            {"invalid value", "'300'", quoted(subject), octet::message});
}

TEST_CASE("custom option scanners stop at the first error and borrow its message", "[parse][errors]") {
    struct address {
        [[= clap::long_arg]] octet value;
    };
    const auto attached = [](const char *message) {
        return rejected_attachment(at(1, "--value=300", 8), {clap::scan_error::value_positive_overflow, message});
    };
    diagnostic<address>({"app", "--value=300"}, attached(octet::message),
                        {"invalid value", "'300'", "'--value'", "IP octet is greater than 255"});
    octet::calls = 0;
    overflow<address>({"app", "--value", "300", "--value", "1", "--help"}, "--value", 2);
    CHECK(octet::calls == 1);
    parse_test::inspect<address>({"app", "--value", "255"},
                                 [](const auto &actual) { CHECK(actual.value.value == 255); });

    const auto rendered = [&] {
        char message[] = "caller-owned message";
        parse_test::argv_input input{"app", "--value=300"};
        const auto previous = std::exchange(octet::message, message);
        const auto result = clap::parse<address>(input.argc(), input.argv());
        octet::message = previous;
        REQUIRE_FALSE(result);
        check_error(result.error(), attached(message), input);
        return result.error().to_string();
    }();
    CHECK(rendered.contains("caller-owned message"));
    CHECK(rendered.contains("'300'"));
}

TEST_CASE("pending positionals retain their original diagnostic when committed", "[parse][errors][collection]") {
    struct octets {
        std::vector<octet> values;
        [[= clap::long_arg]] int port;
        octet last;
    };
    diagnostic<octets>({"app", "300", "--port", "bad"}, rejected(at(3, "bad")), {"invalid value", "'bad'", "'--port'"});
    overflow<octets>({"app", "300", "--port", "1", "2", "--help"}, "VALUES", 1);
    overflow<octets>({"app", "1,300", "--help"}, "VALUES", 1, 2);
    overflow<octets>({"app", "300"}, "LAST", 1);
    overflow<octets>({"app", "1", "300", "--port", "80", "2"}, "VALUES", 2);
    overflow<octets>({"app", "1", "--port", "80", "2", "300"}, "LAST", 5);
    overflow<octets>({"app", "1", "--port", "80", "2,3,300", "4"}, "VALUES", 4, 4);
}

TEST_CASE("minimum vector conversion errors retain their scanner cause and token", "[parse][errors][min_items]") {
    struct octets {
        [[= clap::min_items(2)]] std::vector<octet> values;
        [[= clap::long_arg]] int port = 0;
        octet last;
    };
    overflow<octets>({"app", "--port", "80", "1,300", "--help"}, "VALUES", 3, 2);
    overflow<octets>({"app", "1,2", "3", "300", "4", "--help"}, "VALUES", 3);
}

TEST_CASE("later suffix errors identify the receiving field and original token", "[parse][errors][collection]") {
    struct octets {
        std::vector<octet> values;
        octet first;
        [[= clap::long_arg]] int port;
        octet second;
        octet last;
    };
    overflow<octets>({"app", "10", "1", "--port", "80", "300", "3"}, "SECOND", 5);
    overflow<octets>({"app", "10", "1", "2", "--port", "80", "300"}, "LAST", 6);
}

TEST_CASE("split elements use custom scanners and preserve the first failure", "[parse][errors][delimiter]") {
    struct address_list {
        [[ = clap::long_arg, = clap::short_arg('v') ]] std::vector<octet> values;
        bool operator==(const address_list &) const = default;
    };
    parse_test::success(address_list{{{1}, {255}, {3}}}, {"app", "--values=1,255", "-v3"});
    overflow<address_list>({"app", "--values", "1,300,bad", "--help"}, "--values", 2, 2);
    overflow<address_list>({"app", "-v1,300,bad"}, "-v", 1, 4);
    overflow<address_list>({"app", "--values=1,300,bad"}, "--values", 1, 11);
}

TEST_CASE("child remainders use custom scanners and preserve the first failure", "[parse][errors][remainder]") {
    struct child {
        unsigned prefix;
        [[= clap::remainder]] std::vector<octet> values = {{99}};
    };
    struct root {
        [[= clap::subcommand]] std::variant<std::monostate, child> command;
    };
    parse_test::inspect<root>({"app", "child", "7"},
                              [](const auto &actual) { CHECK(std::get<child>(actual.command).values.empty()); });
    octet::calls = 0;
    parse_test::inspect<root>({"app", "child", "7", "1", "255"}, [](const auto &actual) {
        CHECK(std::get<child>(actual.command).values == std::vector<octet>{{1}, {255}});
    });
    CHECK(octet::calls == 2);
    octet::calls = 0;
    const auto later = overflow<root>({"app", "child", "7", "1", "300", "--help"}, "VALUES", 4);
    CHECK(octet::calls == 2);
    CHECK(later.starts_with("root child:"));
    const auto first = overflow<root>({"app", "child", "7", "300", "1"}, "VALUES", 3);
    CHECK(first.starts_with("root child:"));
    diagnostic<root>({"app", "child", "7", "--", "1"}, rejected(at(3, "--")), {"'--'", "'VALUES'"});
}
} // namespace diagnostic_test

namespace {
struct duration {
    unsigned milliseconds;
    static inline unsigned calls = 0;
    static constexpr char message[] = "Expected a duration in ms";
};
} // namespace

template <>
struct clap::scanner<duration> {
    static std::expected<duration, clap::scan_error> scan(std::string_view text) noexcept {
        ++duration::calls;
        if (!text.ends_with("ms"))
            return std::unexpected(clap::scan_error{clap::scan_error::invalid_literal, duration::message});
        auto value = clap::scanner<unsigned>::scan(text.substr(0, text.size() - 2));
        if (!value)
            return std::unexpected(value.error());
        return duration{*value};
    }
};

namespace diagnostic_test {
TEST_CASE("duration diagnostics point at the first failing piece without rescanning", "[parse][errors][delimiter]") {
    struct retry {
        [[= clap::long_arg]] std::vector<duration> backoff;
    };
    const auto check = [](std::string_view token, std::size_t offset, std::string_view fragment, unsigned calls) {
        CAPTURE(token);
        duration::calls = 0;
        constexpr clap::scan_error cause{clap::scan_error::invalid_literal, duration::message};
        const bool attached = offset == std::string_view{"--backoff="}.size();
        const auto text = diagnostic<retry>({"app", token, "--help"},
                                            rejected(at(1, token, offset, fragment.size()), cause, attached),
                                            {quoted(fragment), duration::message});
        check_choices(text, {});
        CHECK(duration::calls == calls);
    };
    check("--backoff=1ms,1ms,1,1ms", 18, "1", 3);
    check("--backoff=1ms,bad,2ms", 14, "bad", 2);
    check("--backoff=,1ms", 10, "", 1);
    check("--backoff=1ms,", 14, "", 2);
    check("--backoff=", 10, "", 1);
}
} // namespace diagnostic_test
