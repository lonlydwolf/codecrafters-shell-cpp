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

enum class RedirectFd { Stdout = 1, Stderr = 2 };
enum class RedirectMode { Truncate, Append };

struct Redirect {
  RedirectFd fd;
  RedirectMode mode;
  std::string path;
};

struct CommandInvocation {
  std::string name;
  std::vector<std::string> arguments;
  std::vector<Redirect> redirects;
};
} // namespace wolf
