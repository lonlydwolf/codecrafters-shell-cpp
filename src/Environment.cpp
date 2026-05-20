#include "Environment.hpp"
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <ranges>
#include <string_view>
#include <unistd.h>

namespace wolf {
std::optional<std::filesystem::path>
Environment::find_in_path(const std::string_view command) {
  namespace fs = std::filesystem;

  if (command.contains('/')) {
    fs::path p{command};
    if (access(p.c_str(), X_OK) == 0)
      return p;
    return std::nullopt;
  }

  const char *path_raw = std::getenv("PATH");
  if (!path_raw)
    return std::nullopt;

  std::string_view path_env{path_raw};

  for (auto segment : std::views::split(path_env, ':')) {
    std::string_view dir{segment.begin(), segment.end()};
    fs::path full = fs::path(dir) / command;
    if (access(full.c_str(), X_OK) == 0)
      return full;
  }
  return std::nullopt;
}
} // namespace wolf
