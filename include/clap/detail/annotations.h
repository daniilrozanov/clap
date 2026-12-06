#ifndef CLAP_DETAIL_ANNOTATIONS_H
#define CLAP_DETAIL_ANNOTATIONS_H

#include <clap/annotations.h>

#include <array>
#include <cstddef>
#include <meta>
#include <optional>
#include <vector>

namespace clap::detail {

// Read and validate the clap annotations attached to one declaration.
class annotations : private std::vector<annotation> {
    using storage = std::vector<annotation>;

public:
    using const_iterator = storage::const_iterator;
    using const_reverse_iterator = storage::const_reverse_iterator;
    using size_type = storage::size_type;

    // Validate the declaration and collect its recognized clap annotations.
    consteval explicit annotations(std::meta::info declaration) {
        validate(declaration);
        for (auto reflected : std::meta::annotations_of(declaration))
            if (auto value = read_annotation(reflected))
                push_back(*value);
    }

    using storage::empty;
    using storage::size;

    [[nodiscard]] consteval const annotation &operator[](size_type index) const { return storage::operator[](index); }
    [[nodiscard]] consteval const annotation &front() const { return storage::front(); }
    [[nodiscard]] consteval const annotation &back() const { return storage::back(); }
    [[nodiscard]] consteval const_iterator begin() const noexcept { return storage::begin(); }
    [[nodiscard]] consteval const_iterator end() const noexcept { return storage::end(); }
    [[nodiscard]] consteval const_iterator cbegin() const noexcept { return storage::cbegin(); }
    [[nodiscard]] consteval const_iterator cend() const noexcept { return storage::cend(); }
    [[nodiscard]] consteval const_reverse_iterator rbegin() const noexcept { return storage::rbegin(); }
    [[nodiscard]] consteval const_reverse_iterator rend() const noexcept { return storage::rend(); }
    [[nodiscard]] consteval const_reverse_iterator crbegin() const noexcept { return storage::crbegin(); }
    [[nodiscard]] consteval const_reverse_iterator crend() const noexcept { return storage::crend(); }

private:
    // Reject known factories used without their required arguments and repeated singleton markers.
    static consteval void validate(std::meta::info declaration) {
        std::array<unsigned, static_cast<std::size_t>(annotation_kind::size)> counts{};
        for (auto reflected : std::meta::annotations_of(declaration)) {
            const auto type = std::meta::remove_cvref(std::meta::type_of(reflected));
            if (type == std::meta::remove_cvref(^^decltype(description)) ||
                type == std::meta::remove_cvref(^^decltype(value_name)) ||
                type == std::meta::remove_cvref(^^decltype(on_repeat)) ||
                type == std::meta::remove_cvref(^^decltype(negative_names)))
                reject("clap: annotation factory must be called", reflected);
            if (auto value = read_annotation(reflected)) {
                const auto kind = value->kind;
                const bool repeatable = kind == annotation_kind::short_name || kind == annotation_kind::long_name ||
                                        kind == annotation_kind::command_name || kind == annotation_kind::enum_name;
                if (++counts[static_cast<std::size_t>(kind)] > 1 && !repeatable)
                    reject("clap: duplicate singleton annotation", declaration);
            }
        }
    }

    // Recognize clap annotations and normalize bare name factories; ignore foreign annotations.
    static consteval std::optional<annotation> read_annotation(std::meta::info value) {
        using namespace std::meta;
        const auto type = remove_cvref(type_of(value));
        if (type == ^^annotation)
            return extract<annotation>(value);
        if (type == remove_cvref(^^decltype(short_arg)))
            return annotation{.kind = annotation_kind::short_name, .inferred = true};
        if (type == remove_cvref(^^decltype(long_arg)))
            return annotation{.kind = annotation_kind::long_name, .inferred = true};
        if (type == remove_cvref(^^decltype(command_name)))
            return annotation{.kind = annotation_kind::command_name, .inferred = true};
        if (type == remove_cvref(^^decltype(enum_name)))
            return annotation{.kind = annotation_kind::enum_name, .inferred = true};
        return std::nullopt;
    }
};

} // namespace clap::detail

#endif
