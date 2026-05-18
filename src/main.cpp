#include <algorithm>
#include <array>
#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

constexpr int REPL_EXIT = -1;
constexpr int SUCCESS = 0;
constexpr int NOT_FOUND = 127;
constexpr int ERROR = 1;

class wolfShell {

public:
  void run() {
    while (true) {
      std::cout << "$ ";
      std::string input;
      if (!std::getline(std::cin, input)) {
        break;
      }
      int status = run_command(input);
      if (status == REPL_EXIT) {
        break;
      }
    }
  }

private:
  static constexpr std::array<std::string_view, 3> builtins{"echo", "exit",
                                                            "type"};
  static_assert(std::is_sorted(builtins.begin(), builtins.end()),
                "builtins must be sorted");

  int run_command(const std::string &input) {
    std::vector<std::string> tokens;
    tokens = tokenize(input);

    if (tokens.empty()) {
      return SUCCESS;
    }

    std::string command = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());

    if (command == "exit") {
      return REPL_EXIT;
    }
    if (command == "echo") {
      builtin_echo(args);
      return SUCCESS;
    }
    if (command == "type") {
      if (builtin_type(args) == SUCCESS)
        return SUCCESS;
      else
        return ERROR;
    }

    std::cout << command << ": command not found" << "\n";
    return NOT_FOUND;
  }

  std::vector<std::string> tokenize(const std::string &input) {
    std::vector<std::string> tokens;
    std::string token = "";

    for (char c : input) {
      if (c == ' ') {
        if (!token.empty()) {
          tokens.push_back(token);
        }
        token = "";
      } else {
        token += c;
      }
    }
    if (!token.empty()) {
      tokens.push_back(token);
    }

    return tokens;
  }

  bool is_builtin(std::string_view command) {
    return std::binary_search(builtins.begin(), builtins.end(), command);
  }
  void builtin_echo(const std::vector<std::string> &args) {
    bool suppress_newline = false;

    if (!args.empty() && args.at(0) == "-n") {
      suppress_newline = true;
    }

    std::ostringstream output;
    if (suppress_newline) {
      for (size_t i = 1; i < args.size(); i++) {
        if (i > 1)
          output << " ";
        output << args[i];
      }
    } else {
      for (size_t i = 0; i < args.size(); i++) {
        if (i)
          output << " ";
        output << args[i];
      }
      output << "\n";
    }

    std::cout << output.str();
  }

  int builtin_type(std::vector<std::string> &args) {

    bool overall_found = true;

    for (std::string arg : args) {
      if (is_builtin(arg)) {
        std::cout << arg << " is a shell builtin\n";
      } else {
        std::cout << arg << ": not found\n";
        overall_found = false;
      }
    }
    if (overall_found)
      return SUCCESS;
    else
      return ERROR;
  }
};

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  wolfShell shell;
  shell.run();
}
