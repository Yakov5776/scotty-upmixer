#pragma once
#include <array>
#include <filesystem>
namespace Apple {
struct ScottyParameters {
    std::array<float, 34> value{};
    static ScottyParameters Load(const std::filesystem::path &file);
};

} // namespace Apple
