#include "Parser.hpp"
#include "Types.hpp"
#include <cstddef>
#include <expected>
#include <iostream>
#include <optional>
#include <vector>

namespace wolf {

std::expected<CommandInvocation, ShellStatus>
Parser::tokenize(const std::string &input) {
  std::vector<Redirect> redirects;
  std::vector<std::string> tokens;
  std::string token;
  size_t i = 0;

  while (i < input.size()) {
    char c = input[i];

    if (c == '\'') {
      auto res = process_single_quoted(input, i + 1);
      if (!res)
        return std::unexpected(res.error());
      token += res->out;
      i = res->end;
    } else if (c == '"') {
      auto res = process_double_quoted(input, i + 1);
      if (!res)
        return std::unexpected(res.error());
      token += res->out;
      i = res->end;
    } else if (c == '\\') {
      auto res = process_backslash(input, i);
      if (!res)
        return std::unexpected(res.error());
      token += res->out;
      i = res->end;
    } else if (c == '1' || c == '2' || c == '>') {
      auto redir = detect_redirect(input, i, token.empty());
      if (redir) {
        if (!token.empty()) {
          tokens.push_back(std::move(token));
          token = "";
        }
        auto res = process_output_redirect(input, redir->op_end);
        if (!res)
          return std::unexpected(res.error());
        redirects.push_back(Redirect{redir->fd, redir->mode, res->out});
        i = res->end;
      } else {
        token += c;
        i++;
      }
    } else if (c == ' ') {
      if (!token.empty()) {
        tokens.push_back(token);
        token = "";
      }
      i++;
    } else {
      token += c;
      i++;
    }
  }
  if (!token.empty()) {
    tokens.push_back(token);
  }

  if (tokens.empty()) {
    return CommandInvocation{};
  }

  std::string cmd_name = tokens[0];
  std::vector<std::string> cmd_args(tokens.begin() + 1, tokens.end());
  return CommandInvocation{std::move(cmd_name), std::move(cmd_args),
                           std::move(redirects)};
}

std::expected<Parser::ParseResult, ShellStatus>
Parser::process_single_quoted(const std::string &input, size_t start_i) {
  std::string result;
  size_t i = start_i;

  while (i < input.size() && input[i] != '\'') {
    result += input[i];
    i++;
  }
  if (i >= input.size()) {
    std::cerr << "unexpected EOF while looking for matching `''\n";
    return std::unexpected(ShellStatus::UnexpectedEOF);
  }

  return Parser::ParseResult{result, i + 1};
}

std::expected<Parser::ParseResult, ShellStatus>
Parser::process_double_quoted(const std::string &input, size_t start_i) {
  std::string result;
  size_t i = start_i;

  while (i < input.size()) {
    char c = input[i];
    if (c == '"') {
      return Parser::ParseResult{result, i + 1};
    } else if (c == '\\') {
      auto res = process_backslash(input, i);
      if (!res)
        return (std::unexpected(res.error()));
      result += res->out;
      i = res->end;
    } else {
      result += c;
      i++;
    }
  }
  std::cerr << "unexpected EOF while looking for matching `\"'\n";
  return std::unexpected(ShellStatus::UnexpectedEOF);
}

std::expected<Parser::ParseResult, ShellStatus>
Parser::process_backslash(const std::string &input, size_t start_i) {
  std::string result;
  size_t i = start_i;
  if (i + 1 >= input.size()) {
    return std::unexpected(ShellStatus::IncompleteCommand);
  }
  result += input[i + 1];

  return Parser::ParseResult{result, i + 2};
}

std::expected<Parser::ParseResult, ShellStatus>
Parser::process_output_redirect(const std::string &input, size_t start_i) {
  std::string result;
  size_t i = start_i;

  while (i < input.size()) {
    char c = input[i];

    if (c == '\'') {
      auto res = process_single_quoted(input, i + 1);
      if (!res)
        return std::unexpected(res.error());
      result += res->out;
      i = res->end;
    } else if (c == '"') {
      auto res = process_double_quoted(input, i + 1);
      if (!res)
        return std::unexpected(res.error());
      result += res->out;
      i = res->end;
    } else if (c == '\\') {
      auto res = process_backslash(input, i);
      if (!res)
        return std::unexpected(res.error());
      result += res->out;
      i = res->end;
    } else if (c == ' ') {
      if (!result.empty()) {
        break;
      }
      i++;
    } else {
      result += c;
      i++;
    }
  }
  if (!result.empty()) {
    return Parser::ParseResult{result, i};
  }
  return std::unexpected(ShellStatus::IncompleteCommand);
}

std::optional<Parser::RedirectOp>
Parser::detect_redirect(const std::string &input, size_t i, bool token_empty) {

  if (input[i] == '2' && token_empty && i + 1 < input.size() &&
      input[i + 1] == '>') {
    if (i + 2 < input.size() && input[i + 2] == '>')
      return Parser::RedirectOp{RedirectFd::Stderr, RedirectMode::Append,
                                i + 3};
    return Parser::RedirectOp{RedirectFd::Stderr, RedirectMode::Truncate,
                              i + 2};
  }

  if (input[i] == '1' && token_empty && i + 1 < input.size() &&
      input[i + 1] == '>') {
    if (i + 2 < input.size() && input[i + 2] == '>')
      return Parser::RedirectOp{RedirectFd::Stdout, RedirectMode::Append,
                                i + 3};
    return Parser::RedirectOp{RedirectFd::Stdout, RedirectMode::Truncate,
                              i + 2};
  }

  if (input[i] == '>') {
    if (i + 1 < input.size() && input[i + 1] == '>')
      return Parser::RedirectOp{RedirectFd::Stdout, RedirectMode::Append,
                                i + 2};
    return Parser::RedirectOp{RedirectFd::Stdout, RedirectMode::Truncate,
                              i + 1};
  }
  return std::nullopt;
}

} // namespace wolf
