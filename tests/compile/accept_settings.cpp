#include <clap/settings.h>

#include <string_view>

constexpr clap::settings options{
    .on_repeat = clap::repeat_policy::error,
    .negative_names = true,
    .help_names = {clap::short_arg('H'), clap::long_arg("usage")},
    .version = "app 1.2.3",
    .version_names = {clap::long_arg("release")},
};

template <clap::settings Settings>
inline constexpr auto configured = Settings;

static_assert(configured<options>.on_repeat == clap::repeat_policy::error);
static_assert(configured<options>.negative_names);
static_assert(configured<options>.help_names.size == 2);
static_assert(configured<options>.help_names.data[1].long_name.view() == "usage");
static_assert(configured<options>.version.value.view() == "app 1.2.3");
static_assert(configured<options>.version_names.data[0].long_name.view() == "release");
static_assert(clap::settings{}.help_names.data[0].short_name == 'h');
