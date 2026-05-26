#pragma once

#include "Types.hpp"
#include <functional>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace wolf {

class Builtins {
public:
  using BuiltinFunc =
      std::function<ShellStatus(const std::vector<std::string> &)>;

  static bool is_builtin(std::string_view command);
  static ShellStatus execute(const std::string_view command,
                             const std::vector<std::string> &args,
                             const std::vector<Redirect> &redirects);
  static std::vector<std::string_view> builtin_names();

private:
  static const std::map<std::string_view, BuiltinFunc> registry;

  static ShellStatus builtin_echo(const std::vector<std::string> &args);
  static ShellStatus builtin_pwd(const std::vector<std::string> &args);
  static ShellStatus builtin_cd(const std::vector<std::string> &args);
  static ShellStatus builtin_type(const std::vector<std::string> &args);
  static ShellStatus builtin_exit(const std::vector<std::string> &args);
  static ShellStatus builtin_history(const std::vector<std::string> &args);
};
} // namespace wolf
