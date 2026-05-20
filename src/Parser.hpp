#pragma once

#include "Types.hpp"
#include <expected>
#include <string>

namespace wolf {
class Parser {
public:
  static std::expected<CommandInvocation, ShellStatus>
  tokenize(const std::string &input);

private:
  struct ParseResult {
    std::string out;
    std::size_t end;
  };

  static std::expected<ParseResult, ShellStatus>
  process_single_quoted(const std::string &input, size_t start_i);
  static std::expected<ParseResult, ShellStatus>
  process_double_quoted(const std::string &input, size_t start_i);
  static std::expected<ParseResult, ShellStatus>
  process_backslash(const std::string &input, size_t start_i);
  static std::expected<ParseResult, ShellStatus>
  process_output_redirect(const std::string &input, size_t start_i);
};
} // namespace wolf
