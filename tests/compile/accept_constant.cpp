#include <clap/clap.h>

#include <limits>
#include <optional>

// Constant actions follow copy-initialization, so narrowing numeric conversions are allowed.
struct args {
    [[ = clap::long_arg("zero", 0), = clap::long_arg("negative", -1),
       = clap::long_arg("fraction", -0.5) ]] unsigned value;
    [[ = clap::long_arg("whole", 1.0), = clap::long_arg("truncate", 1.5) ]] int integer;
    [[ = clap::long_arg("min", -128), = clap::long_arg("below-min", -129) ]] signed char small;
    [[ = clap::long_arg("max", 255), = clap::long_arg("above-max", 256) ]] unsigned char byte;
    [[
        = clap::long_arg("exact", 9007199254740992ULL), = clap::long_arg("rounded", 9007199254740993ULL),
        = clap::long_arg("integer", 3)
    ]] double number;
    [[
        = clap::long_arg("float", 3.14f), = clap::long_arg("double", 3.14),
        = clap::long_arg("large", std::numeric_limits<double>::max())
    ]] float real;
    [[= clap::short_arg('p', 3.14)]] std::optional<float> precision;
    [[ = clap::long_arg("lower", -9223372036854775808.0),
       = clap::long_arg("upper", 9223372036854775808.0) ]] long long wide;
    [[= clap::long_arg("unsigned", 18446744073709551616.0)]] unsigned long long positive;
    [[ = clap::long_arg("false", false), = clap::long_arg("off", 0) ]] bool flag;
};

auto probe() { return clap::parse<args>(0, nullptr); }
