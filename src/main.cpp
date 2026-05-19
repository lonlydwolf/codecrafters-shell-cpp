#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

constexpr int REPL_EXIT = -1;
constexpr int SUCCESS = 0;
constexpr int NOT_FOUND = 127;
constexpr int ERROR = 1;
constexpr int UNEXPECTED_EOF = 2;
constexpr int INCOMPLETE_COMMAND = 3;
struct ParseResult {
  std::string out;
  std::size_t end;
};

class wolfShell {

public:
  void run() {
    std::string full_input = "";
    while (true) {
      if (full_input.empty())
        std::cout << "$ ";
      else
        std::cout << "> ";
      std::string input;
      if (!std::getline(std::cin, input)) {
        break;
      }
      full_input += input;
      int status = run_command(full_input);
      if (status == REPL_EXIT) {
        break;
      } else if (status == INCOMPLETE_COMMAND) {
        full_input.pop_back();
        continue;
      } else {
        full_input = "";
      }
    }
  }

private:
  static constexpr std::array<std::string_view, 5> builtins{
      "cd", "echo", "exit", "pwd", "type"};
  static_assert(std::is_sorted(builtins.begin(), builtins.end()),
                "builtins must be sorted");

  int run_command(const std::string &input) {
    std::expected<std::vector<std::string>, int> tokens;
    tokens = tokenize(input);
    if (!tokens) {
      return tokens.error();
    }

    if (tokens->empty()) {
      return SUCCESS;
    }

    std::string command = (*tokens)[0];
    std::vector<std::string> args(tokens->begin() + 1, tokens->end());

    if (is_builtin(command)) {
      if (command == "exit") {
        return REPL_EXIT;
      }
      if (command == "echo") {
        builtin_echo(args);
        return SUCCESS;
      }
      if (command == "type") {
        return builtin_type(args);
      }
      if (command == "pwd") {
        return builtin_pwd();
      }
      if (command == "cd") {
        return builtin_cd(args);
      }
    }
    std::string path_command = find_in_path(command);
    if (!path_command.empty()) {
      return executable(path_command, args);
    }

    std::cout << command << ": command not found" << "\n";
    return NOT_FOUND;
  }

  std::expected<std::vector<std::string>, int>
  tokenize(const std::string &input) {
    std::vector<std::string> tokens;
    std::string token = "";
    size_t i = 0;

    while (i < input.size()) {
      char c = input[i];

      if (c == '\'') {
        // Enter single-quote mode
        i++; // Skip the opening '

        while (i < input.size() && input[i] != '\'') {
          token += input[i];
          i++;
        }
        if (i >= input.size()) {
          std::cout << "unexpected EOF while looking for matching `''\n";
          return std::unexpected(UNEXPECTED_EOF);
        }

        i++;
      } else if (c == '"') {
        auto res = process_double_quoted(input, i + 1);
        if (!res) {
          return std::unexpected(res.error());
        }
        token += (*res)->out;
        i = (*res)->end;
      } else if (c == '\\') {
        if (i + 1 >= input.size()) {
          return std::unexpected(INCOMPLETE_COMMAND);
        }
        char c_next = input[i + 1];
        token += c_next;
        i += 2;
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
    return tokens;
  }

  std::expected<std::optional<ParseResult>, int>
  process_double_quoted(const std::string &input, size_t start_i) {
    std::string result = "";
    size_t i = start_i;

    while (i < input.size()) {
      char c = input[i];

      if (c == '"') {
        return ParseResult{result, i + 1};
      } else if (c == '\\') {
        if (i + 1 >= input.size()) {
          return std::unexpected(INCOMPLETE_COMMAND);
        }
        char c_next = input[i + 1];
        result += c_next;
        i += 2;

      }
      // else if(c == '$'){
      // }
      // else if(c == '`'){
      //
      // }
      else {
        result += c;
        i++;
      }
    }
    std::cout << "unexpected EOF while looking for matching `\"'\nunexpected "
                 "EOF while looking for matching `\"'\n";
    return std::unexpected(UNEXPECTED_EOF);
  }

  bool is_builtin(std::string_view command) {
    return std::binary_search(builtins.begin(), builtins.end(), command);
  }

  std::string find_in_path(std::string command) {
    if (command.contains("/")) {
      if (access(command.c_str(), X_OK) == SUCCESS)
        return command;
    }

    std::string path_env = std::getenv("PATH");
    std::stringstream ss(path_env);
    std::string path;
    while (std::getline(ss, path, ':')) {
      std::string full_path = path + "/" + command;
      if (access(full_path.c_str(), X_OK) == SUCCESS)
        return full_path;
    }
    return "";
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

    for (const std::string &arg : args) {
      std::string path_command = find_in_path(arg);
      if (is_builtin(arg)) {
        std::cout << arg << " is a shell builtin\n";
      } else if (!path_command.empty()) {
        std::cout << arg << " is " << path_command << "\n";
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

  int builtin_pwd() {
    std::cout << std::filesystem::current_path().string() << "\n";
    return SUCCESS;
  }

  int builtin_cd(const std::vector<std::string> &args) {
    if (args.size() > 1) {
      std::cout << "cd: too many arguments\n";
      return ERROR;
    }
    try {
      if (!args.empty() && args[0] != "~")
        std::filesystem::current_path(args[0]);
      else if (args.empty())
        std::filesystem::current_path("/");
      else if (args[0] == "~")
        std::filesystem::current_path(std::getenv("HOME"));
    } catch (const std::filesystem::filesystem_error &e) {
      std::cout << "cd: " << args[0] << ": No such file or directory\n";
      return ERROR;
    }
    return SUCCESS;
  }

  int executable(const std::string &command,
                 const std::vector<std::string> &args) {
    pid_t pid = fork();
    if (pid == -1) {
      return ERROR;
    }
    if (pid == 0) {
      std::string program_name = command.substr(command.find_last_of('/') + 1);
      std::vector<char *> argv(args.size() + 2);
      argv[0] = const_cast<char *>(program_name.c_str());
      for (size_t i = 0; i < args.size(); i++) {
        argv[i + 1] = const_cast<char *>(args[i].c_str());
      }
      argv[args.size() + 1] = nullptr;
      execvp(command.c_str(), argv.data());
      _exit(127);
    }
    int status;
    waitpid(pid, &status, 0);
    return WEXITSTATUS(status);
  }
};

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  wolfShell shell;
  shell.run();
}
