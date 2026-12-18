#ifndef CLAP_DETAIL_HELP_H
#define CLAP_DETAIL_HELP_H

#include <clap/detail/schema.h>
#include <clap/detail/utils.h>

#include <algorithm>
#include <cstddef>
#include <optional>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace clap::detail {

// std::optional is not structural; retain nullable text in formatter template arguments.
struct optional_text {
    static_text value{};

    constexpr optional_text(std::nullopt_t) {}
    consteval optional_text(std::string_view text) : value(text) {}

    template <std::size_t N>
    consteval optional_text(const char (&text)[N]) : optional_text(std::string_view{text, N - 1}) {}

    constexpr std::optional<std::string_view> view() const {
        if (value.data)
            return value.view();
        return std::nullopt;
    }
};

consteval static_text child_path(static_text parent, const schema &child) {
    return static_text{std::string(parent.view()) + " " + std::string(child.names().front().view())};
}

constexpr void append_block(std::string &text, std::string_view block) {
    if (block.empty())
        return;
    if (!text.empty())
        text += '\n';
    text += block;
    if (!text.ends_with('\n'))
        text += '\n';
}

struct text_layout {
    std::string_view text;

    constexpr std::size_t width() const {
        std::size_t result = 0;
        for (const auto line : text | std::views::split('\n'))
            result = std::max(result, std::string_view(line).size());
        return result;
    }

    constexpr std::vector<std::string_view> lines(std::size_t width) const {
        std::vector<std::string_view> result;
        auto remaining = text;
        while (!remaining.empty()) {
            const auto newline = remaining.find('\n');
            auto line = remaining.substr(0, newline);
            remaining.remove_prefix(line.size() + (newline != std::string_view::npos));
            if (line.empty()) {
                result.push_back(line);
                continue;
            }
            while (width != 0 && line.size() > width) {
                auto end = line.find_last_of(" \t", width);
                if (end == std::string_view::npos ||
                    line.substr(0, end).find_first_not_of(" \t") == std::string_view::npos)
                    end = width;
                auto part = line.substr(0, end);
                const auto last = part.find_last_not_of(" \t");
                result.push_back(part.substr(0, last == std::string_view::npos ? 0 : last + 1));
                line.remove_prefix(end);
                const auto next = line.find_first_not_of(" \t");
                line.remove_prefix(next == std::string_view::npos ? line.size() : next);
            }
            if (!line.empty())
                result.push_back(line);
        }
        return result;
    }

    constexpr std::string render(std::size_t width, std::size_t indent) const {
        std::string result;
        for (const auto line : lines(width)) {
            if (!line.empty()) {
                result.append(indent, ' ');
                result += line;
            }
            result += '\n';
        }
        return result;
    }
};

struct item_layout {
    text_layout names;
    text_layout description;

    constexpr std::string render(std::size_t width, std::size_t names_width) const {
        const auto indent = width == 0 ? 2 : std::min<std::size_t>(2, width - 1);
        const auto column = indent + names_width + 2;
        if (width != 0 && column >= width) {
            const auto description_indent = std::min<std::size_t>(4, width - 1);
            return names.render(width - indent, indent) +
                   description.render(width - description_indent, description_indent);
        }

        std::string text;
        const auto left = names.lines(0);
        const auto right = description.lines(width == 0 ? 0 : width - column);
        for (const auto i : std::views::indices(std::max(left.size(), right.size()))) {
            const auto name = i < left.size() ? left[i] : std::string_view{};
            const auto details = i < right.size() ? right[i] : std::string_view{};
            if (!name.empty()) {
                text.append(indent, ' ');
                text += name;
            }
            if (!details.empty()) {
                text.append(column - (name.empty() ? 0 : indent + name.size()), ' ');
                text += details;
            }
            text += '\n';
        }
        return text;
    }
};

struct usage_layout {
    text_layout prefix;

    constexpr std::string render(std::span<const std::string> entries, std::size_t width) const {
        if (width == 0) {
            std::string text(prefix.text);
            for (const auto &entry : entries)
                text += " " + entry;
            return text + "\n";
        }

        const auto prefix_width = prefix.width() + 1;
        const auto indent = prefix_width < width ? prefix_width : std::min<std::size_t>(2, width - 1);
        const auto prefix_lines = prefix.lines(width);
        std::string text;
        for (const auto line : prefix_lines)
            text += std::string(line) + "\n";
        text.pop_back();
        auto column = prefix_lines.back().size();
        for (const auto &entry : entries) {
            const auto lines = text_layout{entry}.lines(width - indent);
            for (const auto i : std::views::indices(lines.size())) {
                if (i == 0 && column + 1 + lines[i].size() <= width) {
                    text += ' ';
                    ++column;
                } else {
                    text += '\n';
                    text.append(indent, ' ');
                    column = indent;
                }
                text += lines[i];
                column += lines[i].size();
            }
        }
        return text + "\n";
    }
};

} // namespace clap::detail

#endif
