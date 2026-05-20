#pragma once

#include <filesystem>
#include <optional>
#include <string_view>

namespace wolf {
class Environment {
public:
  static std::optional<std::filesystem::path>
  find_in_path(const std::string_view command);
};
} // namespace wolf
