#include "Environment.hpp"
#include "Builtins.hpp"
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <ranges>
#include <string_view>
#include <system_error>
#include <unistd.h>
#include <vector>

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

std::vector<std::string>
Environment::find_completions(std::string_view prefix) {
  std::vector<std::string> results;

  for (const auto name : wolf::Builtins::builtin_names())
    if (name.starts_with(prefix))
      results.push_back(std::string(name));

  const char *path_raw = std::getenv("PATH");
  if (!path_raw)
    return results;

  std::string_view path_env{path_raw};

  for (auto segment : std::views::split(path_env, ':')) {
    std::string_view dir{segment.begin(), segment.end()};
    std::error_code ec;
    for (const auto &entry : std::filesystem::directory_iterator(dir, ec)) {
      if (ec)
        continue;
      auto name = entry.path().filename().string();
      if (name.starts_with(prefix) && access(entry.path().c_str(), X_OK) == 0)
        results.push_back(name);
    }
  }

  std::sort(results.begin(), results.end());
  results.erase(std::unique(results.begin(), results.end()), results.end());

  return results;
}
} // namespace wolf
