#include <clap/detail/nothrow.h>

#include <string>
#include <string_view>
#include <variant>

struct BorrowedText {
    explicit BorrowedText(std::string_view) noexcept;
};

struct ThrowingText {
    explicit ThrowingText(std::string_view);
};

static_assert(clap::detail::nothrow_conversion<int>);
static_assert(clap::detail::nothrow_conversion<bool>);
static_assert(clap::detail::nothrow_conversion<std::string_view>);
static_assert(clap::detail::nothrow_conversion<BorrowedText>);
static_assert(!clap::detail::nothrow_conversion<ThrowingText>);
static_assert(!clap::detail::nothrow_conversion<std::string>);

struct Empty {};

struct Child {
    [[= clap::long_arg]] int value = 0;
};

struct Allocating {
    std::string value;
};

using Commands = std::variant<std::monostate, Child>;

struct Root {
    [[= clap::subcommand]] Commands command;
};

struct ThrowingRoot {
    [[= clap::subcommand]] std::variant<std::monostate, Allocating> command;
};

static_assert(clap::nothrow_parseable<Empty>);
static_assert(clap::nothrow_parseable<Root>);
static_assert(!clap::nothrow_parseable<ThrowingRoot>);

int main() {}
