#include <clap/parse.h>

#include "../support.hpp"

#include <cstdlib>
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

template <typename Args, clap::settings Options = clap::settings{}, typename Check>
void allocation_free(std::initializer_list<std::string_view> command, Check check) {
    STATIC_REQUIRE(clap::nothrow_parseable<Args, Options>);
    parse_test::argv_input input(command);
    auto argv_result = [&] {
        allocation_block block;
        return clap::parse<Args, Options>(input.argc(), input.argv());
    }();
    check(argv_result, std::size_t{1});
    auto span_result = [&] {
        allocation_block block;
        return clap::parse<Args, Options>(std::span(command.begin() + 1, command.size() - 1));
    }();
    check(span_result, std::size_t{0});
}

template <typename Args>
void allocation_failure(std::initializer_list<std::string_view> command) {
    STATIC_REQUIRE_FALSE(clap::nothrow_parseable<Args>);
    parse_test::argv_input input(command);
    const auto argv_parse = [&] {
        allocation_block block;
        return clap::parse<Args>(input.argc(), input.argv());
    };
    const auto span_parse = [&] {
        allocation_block block;
        return clap::parse<Args>(std::span(command.begin() + 1, command.size() - 1));
    };
    CHECK_THROWS_AS(argv_parse(), std::bad_alloc);
    CHECK_THROWS_AS(span_parse(), std::bad_alloc);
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
    allocation_free<Empty>({"app", unknown}, [&](const auto &result, std::size_t index) {
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::unknown_option);
        CHECK(result.error().argument_index == index);
        CHECK(result.error().context == unknown);
        CHECK(result.error().to_string() == "Unknown option: " + unknown);
    });
    allocation_free<Number>({"app"}, [](const auto &result, std::size_t) {
        REQUIRE_FALSE(result);
        CHECK(result.error().code == clap::parse_errc::missing_required_argument);
        CHECK_FALSE(result.error().argument_index);
    });
    for (const auto value : {"bad", "1e999999", "1e-999999"}) {
        allocation_free<Number>({"app", "--value", value}, [](const auto &result, std::size_t index) {
            REQUIRE_FALSE(result);
            CHECK(result.error().code == clap::parse_errc::invalid_value);
            CHECK(result.error().argument_index == index + 1);
        });
    }
}

TEST_CASE("terminal requests and nested scalar results survive allocation failure", "[parse][noexcept][allocation]") {
    constexpr clap::settings options{
        .version = "An application version description long enough to exceed small-string storage",
    };
    allocation_free<Number, options>({"app", "--help"}, [](const auto &result, std::size_t) {
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::help_request>(*result));
        CHECK_FALSE(std::get<clap::help_request>(*result).text.empty());
    });
    allocation_free<Number, options>({"app", "--version"}, [&](const auto &result, std::size_t) {
        REQUIRE(result);
        REQUIRE(std::holds_alternative<clap::version_request>(*result));
        CHECK(std::get<clap::version_request>(*result).text == options.version.value.view());
    });
    allocation_free<Root>({"app", "number", "--value", "1.25"}, [](const auto &result, std::size_t) {
        REQUIRE(result);
        const auto &root = std::get<Root>(*result);
        REQUIRE(std::holds_alternative<Number>(root.command));
        CHECK(std::get<Number>(root.command).value == 1.25);
    });
}

TEST_CASE("string conversion allocation failures propagate", "[parse][noexcept][allocation]") {
    const std::string text(512, 'x');
    allocation_failure<Text>({"app", text});
    allocation_failure<OptionalText>({"app", text});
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
    const std::string_view tokens[]{token};
    auto result = clap::parse<Empty>(tokens);
    REQUIRE_FALSE(result);
    const auto format = [&] {
        allocation_block block;
        return result.error().to_string();
    };
    CHECK_THROWS_AS(format(), std::bad_alloc);
    CHECK(result.error().to_string() == "Unknown option: " + token);
}
