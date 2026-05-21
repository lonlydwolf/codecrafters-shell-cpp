#pragma once

#include "Types.hpp"
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace wolf {

class Executor {
public:
  static int execute(const std::filesystem::path &command_path,
                     const std::vector<std::string> &args,
                     const std::vector<Redirect> &redirects);
};
} // namespace wolf
