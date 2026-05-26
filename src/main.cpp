#include "Builtins.hpp"
#include "Environment.hpp"
#include "Executor.hpp"
#include "Parser.hpp"
#include "Types.hpp"
#include <cstdlib>
#include <expected>
#include <iostream>
#include <optional>
#include <readline/history.h>
#include <readline/readline.h>
#include <string>

static char *completion_generator(const char *text, int state);
static char **wolf_completion(const char *text, int start, int end);

class WolfShell {

public:
  WolfShell();
  void run();

private:
  int last_exit_code = 0;
  std::string history_path_;
  wolf::ShellStatus run_command(const std::string &input);
};

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  WolfShell shell;
  shell.run();
}

static char *completion_generator(const char *text, int state) {
  static std::vector<std::string> candidates;
  static size_t index;

  if (state == 0) {
    candidates = wolf::Environment::find_completions(text);
    index = 0;
  }

  if (index < candidates.size())
    return strdup(candidates[index++].c_str());
  return nullptr;
}

static char **wolf_completion(const char *text, int start, int end) {
  if (start == 0) {
    if (std::string(text).find('/') != std::string::npos)
      return nullptr;

    rl_attempted_completion_over = 1;

    using ReadlineCompFunc = char *(*)(const char *, int);
    return rl_completion_matches(
        text, reinterpret_cast<ReadlineCompFunc>(completion_generator));
  }

  return nullptr;
}

WolfShell::WolfShell() {
  rl_attempted_completion_function =
      reinterpret_cast<decltype(rl_attempted_completion_function)>(
          wolf_completion);

  const char *history_file = std::getenv("HISTFILE");
  const char *home = std::getenv("HOME");
  WolfShell::history_path_ =
      history_file
          ? std::string(history_file)
          : (home ? std::string(home) + "/.wolf_history" : ".wolf_history");
}

void WolfShell::run() {
  std::cout << "DEBUG: Operating history from: " << history_path_ << "\n";

  read_history(WolfShell::history_path_.c_str());
  std::string full_input = "";
  while (true) {
    const char *prompt = full_input.empty() ? "$ " : "> ";
    char *raw = readline(prompt);

    if (!raw)
      break;

    if (*raw != '\0')
      add_history(raw);

    std::string input(raw);

    free(raw);

    full_input += input;
    wolf::ShellStatus status = run_command(full_input);
    if (status == wolf::ShellStatus::ReplExit) {
      break;
    } else if (status == wolf::ShellStatus::IncompleteCommand) {
      full_input += '\n';
      continue;
    } else {
      full_input = "";
    }
  }
  write_history(WolfShell::history_path_.c_str());
}

wolf::ShellStatus WolfShell::run_command(const std::string &input) {
  auto parsed = wolf::Parser::tokenize(input);

  if (!parsed)
    return parsed.error();

  if (parsed->name.empty())
    return wolf::ShellStatus::Success;

  const std::vector<wolf::Redirect> &redirects = parsed->redirects;
  const std::string &command = parsed->name;
  const std::vector<std::string> &args = parsed->arguments;

  if (wolf::Builtins::is_builtin(command)) {
    auto status = wolf::Builtins::execute(command, args, redirects);
    if (status == wolf::ShellStatus::Success ||
        status == wolf::ShellStatus::Error)
      last_exit_code = static_cast<int>(status);
    return status;
  }
  auto path_command = wolf::Environment::find_in_path(command);
  if (path_command) {
    last_exit_code = wolf::Executor::execute(*path_command, args, redirects);
    return wolf::ShellStatus::Success;
  }

  std::cerr << command << ": command not found" << "\n";
  last_exit_code = 127;
  return wolf::ShellStatus::NotFound;
}
