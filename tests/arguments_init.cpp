#include <clap/clap.h>

template <typename T>
using vec = std::vector<T>;

using clap::detail::argument;
using enum argument::Kind;
using enum argument::NamedSemantic;
using enum argument::Requirement;
using enum argument::Appearance;
using vec_int = std::vector<int>;

// clang-format off
struct A {
    [[=clap::long_arg]]
    int a;

    [[=clap::short_arg]]
    int b;

    int c;

    std::vector<int> d;

    [[=clap::short_arg]]
    std::vector<int> e;

    vec<int> f;

    vec_int g;

    int h = 5;

    std::optional<int> i;

    [[=clap::short_arg('m')]]
    int j;
};
// clang-format on

static_assert(argument(^^A::a).kind == Named);
static_assert(argument(^^A::a).named_semantic == Value);
static_assert(argument(^^A::a).requirement == Required);
static_assert(argument(^^A::a).appearance == Single);
static_assert(argument(^^A::a).shortname == std::nullopt);

static_assert(argument(^^A::b).kind == Named);
static_assert(argument(^^A::b).named_semantic == Value);
static_assert(argument(^^A::b).requirement == Required);
static_assert(argument(^^A::b).appearance == Single);
static_assert(argument(^^A::b).shortname == 'b');

static_assert(argument(^^A::c).kind == Positional);
static_assert(argument(^^A::c).named_semantic == None);
static_assert(argument(^^A::c).requirement == Required);
static_assert(argument(^^A::c).appearance == Single);
static_assert(argument(^^A::c).shortname == std::nullopt);

static_assert(argument(^^A::d).kind == Positional);
static_assert(argument(^^A::d).named_semantic == None);
static_assert(argument(^^A::d).requirement == Optional);
static_assert(argument(^^A::d).appearance == Multiple);
static_assert(argument(^^A::d).shortname == std::nullopt);

static_assert(argument(^^A::e).kind == Named);
static_assert(argument(^^A::e).named_semantic == Value);
static_assert(argument(^^A::e).requirement == Optional);
static_assert(argument(^^A::e).appearance == Multiple);
static_assert(argument(^^A::e).shortname == 'e');

static_assert(argument(^^A::f).kind == Positional);
static_assert(argument(^^A::f).named_semantic == None);
static_assert(argument(^^A::f).requirement == Optional);
static_assert(argument(^^A::f).appearance == Multiple);
static_assert(argument(^^A::f).shortname == std::nullopt);

static_assert(argument(^^A::g).kind == Positional);
static_assert(argument(^^A::g).named_semantic == None);
static_assert(argument(^^A::g).requirement == Optional);
static_assert(argument(^^A::g).appearance == Multiple);
static_assert(argument(^^A::g).shortname == std::nullopt);

static_assert(argument(^^A::h).kind == Positional);
static_assert(argument(^^A::h).named_semantic == None);
static_assert(argument(^^A::h).requirement == Optional);
static_assert(argument(^^A::h).appearance == Single);
static_assert(argument(^^A::h).shortname == std::nullopt);

static_assert(argument(^^A::i).kind == Positional);
static_assert(argument(^^A::i).named_semantic == None);
static_assert(argument(^^A::i).requirement == Optional);
static_assert(argument(^^A::i).appearance == Single);
static_assert(argument(^^A::i).shortname == std::nullopt);

static_assert(argument(^^A::j).kind == Named);
static_assert(argument(^^A::j).named_semantic == Value);
static_assert(argument(^^A::j).requirement == Required);
static_assert(argument(^^A::j).appearance == Single);
static_assert(argument(^^A::j).shortname == 'm');

int main() {}
