#include "Builtins.hpp"
#include "Environment.hpp"
#include "Executor.hpp"
#include "Parser.hpp"
#include "Types.hpp"
#include <cassert>
#include <cstddef>
#include <cstdlib>
#include <expected>
#include <iostream>
#include <optional>
#include <string>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

class WolfShell {

public:
  void run();

private:
  int last_exit_code = 0;
  wolf::ShellStatus run_command(const std::string &input);
};

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  WolfShell shell;
  shell.run();
}

void WolfShell::run() {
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
    wolf::ShellStatus status = run_command(full_input);
    if (status == wolf::ShellStatus::ReplExit) {
      break;
    } else if (status == wolf::ShellStatus::IncompleteCommand) {
      full_input.pop_back();
      continue;
    } else {
      full_input = "";
    }
  }
}

wolf::ShellStatus WolfShell::run_command(const std::string &input) {
  auto parsed = wolf::Parser::tokenize(input);

  if (!parsed)
    return parsed.error();

  if (parsed->name.empty())
    return wolf::ShellStatus::Success;

  const std::string &output_target = parsed->output_target;
  const std::string &command = parsed->name;
  const std::vector<std::string> &args = parsed->arguments;

  if (wolf::Builtins::is_builtin(command)) {
    auto status = wolf::Builtins::execute(command, args, output_target);
    last_exit_code = static_cast<int>(status);
    return status;
  }
  auto path_command = wolf::Environment::find_in_path(command);
  if (path_command) {
    last_exit_code =
        wolf::Executor::execute(*path_command, args, output_target);
    return wolf::ShellStatus::Success;
  }

  std::cerr << command << ": command not found" << "\n";
  last_exit_code = 127;
  return wolf::ShellStatus::NotFound;
}
