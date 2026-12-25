#include <clap/parse.h>

#include "../support.hpp"

#include <cstdlib>
#include <filesystem>
#include <limits>
#include <new>

namespace {
thread_local bool allocations_disabled = false;

struct allocation_block {
    allocation_block() { allocations_disabled = true; }
    ~allocation_block() { allocations_disabled = false; }
};

struct Empty {};

struct Number {
    [[= clap::long_arg]] double value;
};

struct Text {
    std::string value;
};

struct OptionalText {
    std::optional<std::string> value;
};

struct Collection {
    std::vector<int> values;
};

struct Remainder {
    [[= clap::remainder]] std::vector<std::string> values;
};

struct Constant {
    [[= clap::long_arg("preset",
                       "A constant string long enough to require dynamically allocated storage")]] std::string value;
};

struct Root {
    [[= clap::subcommand]] std::variant<std::monostate, Number> command;
};

template <typename Args, typename Check>
void allocation_free(std::initializer_list<std::string_view> command, Check check) {
    STATIC_REQUIRE(clap::nothrow_parseable<Args>);
    parse_test::argv_input input(command);
    auto argv_result = [&] {
        allocation_block block;
        return clap::parse<Args>(input.argc(), input.argv());
    }();
    check(argv_result);
}

template <typename Args>
void allocation_failure(std::initializer_list<std::string_view> command) {
    STATIC_REQUIRE_FALSE(clap::nothrow_parseable<Args>);
    parse_test::argv_input input(command);
    const auto argv_parse = [&] {
        allocation_block block;
        return clap::parse<Args>(input.argc(), input.argv());
    };
    CHECK_THROWS_AS(argv_parse(), std::bad_alloc);
}
} // namespace

void *operator new(std::size_t size) {
    if (allocations_disabled)
        throw std::bad_alloc{};
    if (void *memory = std::malloc(size ? size : 1))
        return memory;
    throw std::bad_alloc{};
}

void *operator new[](std::size_t size) { return ::operator new(size); }
void operator delete(void *memory) noexcept { std::free(memory); }
void operator delete[](void *memory) noexcept { std::free(memory); }
void operator delete(void *memory, std::size_t) noexcept { std::free(memory); }
void operator delete[](void *memory, std::size_t) noexcept { std::free(memory); }

TEST_CASE("parser error construction survives allocation failure", "[parse][noexcept][allocation]") {
    const std::string unknown = "--unknown-" + std::string(512, 'x');
    allocation_free<Empty>({"app", unknown}, [&](const auto &result) {
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == clap::parse_errc::unknown_option);
        REQUIRE(result.error().location());
        CHECK(result.error().location()->argument_index == 1);
        CHECK(result.error().location()->token == unknown);
        CHECK(result.error().to_string().contains("'" + unknown + "'"));
    });
    allocation_free<Number>({"app"}, [](const auto &result) {
        REQUIRE_FALSE(result);
        CHECK(result.error().code() == clap::parse_errc::missing_required_argument);
        CHECK_FALSE(result.error().location());
    });
    constexpr const char *invalid[]{"bad", "1e999999", "1e-999999"};
    for (const auto value : invalid) {
        allocation_free<Number>({"app", "--value", value}, [](const auto &result) {
            REQUIRE_FALSE(result);
            CHECK(result.error().code() == clap::parse_errc::invalid_value);
            REQUIRE(result.error().location());
            CHECK(result.error().location()->argument_index == 2);
        });
    }
    allocation_free<Root>({"app", "number", "--value=1e999999"}, [](const auto &result) {
        REQUIRE_FALSE(result);
        const auto copy = [&] {
            allocation_block block;
            return result.error();
        }();
        REQUIRE(copy.location());
        CHECK(copy.location()->fragment() == "1e999999");
        REQUIRE(copy.cause());
        CHECK(copy.cause()->code() == clap::scan_error::value_positive_overflow);
        const auto text = copy.to_string();
        CHECK(text.starts_with("root number:"));
        CHECK(text.contains("invalid value"));
        CHECK(text.contains("'1e999999'"));
        CHECK(text.contains("'--value'"));
        CHECK(text.contains("Value is above the maximum"));
    });
}

TEST_CASE("diagnostic inspection requires no allocation", "[parse][noexcept][allocation]") {
    allocation_free<Number>({"app", "--value=wrong"}, [](const auto &result) {
        REQUIRE_FALSE(result);
        const auto inspected = [&] {
            allocation_block block;
            const auto &error = result.error();
            return error.code() == clap::parse_errc::invalid_value && !error.supplied() &&
                   error.context() == clap::input_context::ordinary && error.starts_attached_value() &&
                   error.location() && error.location()->fragment() == "wrong" && error.cause() &&
                   error.cause()->code() == clap::scan_error::invalid_scanned_value;
        }();
        CHECK(inspected);
    });
}

TEST_CASE("minimum item diagnostics require no allocation", "[parse][noexcept][allocation][min_items]") {
    struct Minimum {
        [[= clap::min_items(std::numeric_limits<std::size_t>::max())]] std::vector<int> values;
    };
    const auto result = [] {
        allocation_block block;
        return clap::parse<Minimum>(0, nullptr);
    }();
    REQUIRE_FALSE(result);
    const auto &error = result.error();
    CHECK(error.code() == clap::parse_errc::too_few_values);
    CHECK(error.supplied() == 0);
    CHECK_FALSE(error.location());
    CHECK_FALSE(error.cause());
    const auto text = error.to_string();
    CHECK(text.contains("at least " + std::to_string(std::numeric_limits<std::size_t>::max())));
    CHECK(text.contains("'VALUES'"));
    CHECK(text.contains("got 0"));
}

TEST_CASE("help and nested scalar results survive allocation failure", "[parse][noexcept][allocation]") {
    allocation_free<Number>({"app", "--help"}, [](const auto &result) {
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::help_request>(*result));
        CHECK_FALSE(std::get<clap::help_request>(*result).text.empty());
    });
    allocation_free<Root>({"app", "number", "--value", "1.25"}, [](const auto &result) {
        REQUIRE(result);
        const auto &root = std::get<Root>(*result);
        REQUIRE(std::holds_alternative<Number>(root.command));
        CHECK(std::get<Number>(root.command).value == 1.25);
    });
    struct Nested {
        [[= clap::subcommand]] std::variant<std::monostate, Root> command;
    };
    allocation_free<Nested>({"app", "help", "root", "number"}, [](const auto &result) {
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::help_request>(*result));
        CHECK(std::get<clap::help_request>(*result).text.starts_with("Usage: nested root number "));
    });
}

TEST_CASE("string conversion allocation failures propagate", "[parse][noexcept][allocation]") {
    const std::string text(512, 'x');
    allocation_failure<Text>({"app", text});
    allocation_failure<OptionalText>({"app", text});
}

TEST_CASE("path conversion allocation failures propagate", "[parse][noexcept][allocation][path]") {
    struct args {
        std::filesystem::path value;
    };
    const std::string text(512, 'x');
    allocation_failure<args>({"app", text});
}

TEST_CASE("string views and their constants parse without allocation", "[parse][noexcept][allocation][string_view]") {
    struct args {
        std::string_view value;
        [[= clap::long_arg]] std::optional<std::string_view> optional;
        [[= clap::long_arg("preset", "constant text")]] std::string_view constant;
    };
    STATIC_REQUIRE(noexcept(clap::parse<args>(0, nullptr)));
    const std::string text(512, 'x');
    allocation_free<args>({"app", text, "--optional", text, "--preset"}, [&](const auto &result) {
        REQUIRE(result);
        REQUIRE(std::holds_alternative<args>(*result));
        const auto &actual = std::get<args>(*result);
        CHECK(actual.value == text);
        CHECK(actual.optional == text);
        CHECK(actual.constant == "constant text");
    });
}

TEST_CASE("collection insertion allocation failures propagate", "[parse][noexcept][allocation]") {
    allocation_failure<Collection>({"app", "1"});
}

TEST_CASE("raw capture allocation failures propagate", "[parse][noexcept][allocation]") {
    allocation_failure<Remainder>({"app", "literal"});
}

TEST_CASE("constant string allocation failures propagate", "[parse][noexcept][allocation]") {
    allocation_failure<Constant>({"app", "--preset"});
}

TEST_CASE("diagnostic formatting allocation failures occur outside parsing", "[parse][noexcept][allocation]") {
    const std::string token = "--unknown-" + std::string(512, 'x');
    const char *tokens[]{"app", token.c_str()};
    auto result = clap::parse<Empty>(2, tokens);
    REQUIRE_FALSE(result);
    const auto format = [&] {
        allocation_block block;
        return result.error().to_string();
    };
    CHECK_THROWS_AS(format(), std::bad_alloc);
    CHECK(result.error().to_string().contains("'" + token + "'"));
}
