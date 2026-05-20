#pragma once

#include <string>
#include <vector>

namespace wolf {

enum class ShellStatus : int {
  UnexpectedEOF = 2,
  IncompleteCommand = 3,
  Success = 0,
  Error = 1,
  NotFound = 127,
  ReplExit = -1,
};

struct CommandInvocation {
  std::string name;
  std::vector<std::string> arguments;
  std::string output_target;
};
} // namespace wolf
