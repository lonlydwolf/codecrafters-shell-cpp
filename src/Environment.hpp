#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace wolf {
class Environment {
public:
  static std::optional<std::filesystem::path>
  find_in_path(const std::string_view command);
  static std::vector<std::string> find_completions(std::string_view prefix);
};
} // namespace wolf
