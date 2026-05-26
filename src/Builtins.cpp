#include "Builtins.hpp"
#include "Environment.hpp"
#include "Types.hpp"
#include <cstddef>
#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <unistd.h>
#include <vector>

extern "C" {
#include <readline/history.h>
#include <readline/readline.h>
}

namespace wolf {

const std::map<std::string_view, Builtins::BuiltinFunc> Builtins::registry = {

    {"echo", Builtins::builtin_echo}, {"pwd", Builtins::builtin_pwd},
    {"cd", Builtins::builtin_cd},     {"type", Builtins::builtin_type},
    {"exit", Builtins::builtin_exit}, {"history", Builtins::builtin_history},
};

std::vector<std::string_view> Builtins::builtin_names() {
  std::vector<std::string_view> names;
  names.reserve(registry.size());
  for (const auto &[name, _] : registry)
    names.push_back(name);

  return names;
}

bool Builtins::is_builtin(std::string_view command) {
  return registry.contains(command);
}

ShellStatus Builtins::execute(const std::string_view command,
                              const std::vector<std::string> &args,
                              const std::vector<Redirect> &redirects) {
  auto it = registry.find(command);
  if (it != registry.end()) {
    std::vector<int> saved_fds;
    for (const auto &redir : redirects) {
      int target_fd = static_cast<int>(redir.fd);
      int saved = dup(target_fd);
      if (saved < 0) {
        for (int s : saved_fds)
          close(s);
        return ShellStatus::Error;
      }
      saved_fds.push_back(saved);

      int flags = O_WRONLY | O_CREAT |
                  (redir.mode == RedirectMode::Append ? O_APPEND : O_TRUNC);
      int fd = open(redir.path.c_str(), flags, 0644);
      if (fd < 0) {
        for (int s : saved_fds)
          close(s);
        return ShellStatus::Error;
      }
      dup2(fd, target_fd);
      close(fd);
    }
    ShellStatus status = it->second(args);

    for (size_t j = 0; j < redirects.size(); ++j) {
      int target_fd = static_cast<int>(redirects[j].fd);
      dup2(saved_fds[j], target_fd);
      close(saved_fds[j]);
    }

    return status;
  }
  return ShellStatus::NotFound;
}

ShellStatus Builtins::builtin_echo(const std::vector<std::string> &args) {
  size_t start = 0;
  bool suppress_newline = false;

  if (!args.empty() && args[0] == "-n") {
    suppress_newline = true;
    start = 1;
  }

  for (size_t i = start; i < args.size(); i++) {
    if (i > start)
      std::cout << ' ';
    std::cout << args[i];
  }
  if (!suppress_newline)
    std::cout << '\n';
  return ShellStatus::Success;
}

ShellStatus Builtins::builtin_pwd(const std::vector<std::string> &args) {
  if (!args.empty()) {
    std::cout << "pwd: too many arguments\n";
    return ShellStatus::Error;
  }
  std::cout << std::filesystem::current_path().string() << "\n";
  return ShellStatus::Success;
}

ShellStatus Builtins::builtin_cd(const std::vector<std::string> &args) {
  if (args.size() > 1) {
    std::cerr << "cd: too many arguments\n";
    return ShellStatus::Error;
  }

  std::filesystem::path target;
  if (args.empty() || args[0] == "~") {
    const char *home = std::getenv("HOME");
    if (!home) {
      std::cerr << "cd: HOME not set\n";
      return ShellStatus::Error;
    }
    target = home;
  } else {
    target = args[0];
  }

  std::error_code ec;
  std::filesystem::current_path(target, ec);
  if (ec) {
    std::cerr << "cd: " << target.string() << ": " << ec.message() << "\n";
    return ShellStatus::Error;
  }

  return ShellStatus::Success;
}

ShellStatus Builtins::builtin_type(const std::vector<std::string> &args) {

  bool overall_found = true;

  for (const std::string &arg : args) {
    auto path_command = wolf::Environment::find_in_path(arg);
    if (Builtins::is_builtin(arg)) {
      std::cout << arg << " is a shell builtin\n";
    } else if (path_command) {
      std::cout << arg << " is " << path_command->string() << "\n";
    } else {
      std::cout << arg << ": not found\n";
      overall_found = false;
    }
  }
  if (overall_found)
    return ShellStatus::Success;
  else
    return ShellStatus::Error;
}

ShellStatus Builtins::builtin_exit(const std::vector<std::string> &args) {
  return ShellStatus::ReplExit;
}

ShellStatus Builtins::builtin_history(const std::vector<std::string> &args) {

  static int last_appended_index = 0;

  if (last_appended_index > history_length) {
    last_appended_index = 0;
  }

  if (!args.empty()) {
    if (args[0] == "-r") {
      if (args.size() < 2) {
        std::cerr << "history: -r: option requires an argument\n";
        return ShellStatus::Error;
      }
      if (read_history(args[1].c_str()) != 0) {
        std::cerr << "history: " << args[1] << ": cannot read history file\n";
        return ShellStatus::Error;
      }
      return ShellStatus::Success;
    }

    if (args[0] == "-w") {
      if (args.size() < 2) {
        std::cerr << "hsitory: -w: option requires an argument\n";
        return ShellStatus::Error;
      }
      if (write_history(args[1].c_str()) != 0) {
        std::cerr << "history: " << args[1] << ": cannot write history file\n";
        return ShellStatus::Error;
      }
      return ShellStatus::Success;
    }

    if (args[0] == "-a") {
      if (args.size() < 2) {
        std::cerr << "history: -a: option requires an argument\n";
        return ShellStatus::Error;
      }
      std::ofstream history_file(args[1], std::ios::app);
      if (!history_file.is_open()) {
        std::cerr << "history: " << args[1]
                  << ": cannot append to history file\n";
        return ShellStatus::Error;
      }
      for (int i = last_appended_index; i < history_length; i++) {
        HIST_ENTRY *entry = history_get(i + history_base);
        if (entry && entry->line)
          history_file << entry->line << "\n";
      }
      last_appended_index = history_length;
      return ShellStatus::Success;
    }
  }

  int total_entries = history_length;
  if (total_entries <= 0)
    return ShellStatus::Success;

  int count_to_print = total_entries;

  if (!args.empty()) {

    try {
      size_t processed_chars;
      int parsed_num = std::stoi(args[0], &processed_chars);

      if (processed_chars != args[0].size() || parsed_num < 0) {
        std::cerr << "history: " << args[0] << ": numeric argument required\n";
        return ShellStatus::Error;
      }
      count_to_print = std::min(parsed_num, total_entries);
    } catch (...) {
      std::cerr << "history: " << args[0] << ": numeric argument required\n";
      return ShellStatus::Error;
    }
  }

  int start_index = total_entries - count_to_print;

  for (int i = start_index; i < total_entries; i++) {
    HIST_ENTRY *entry = history_get(i + history_base);
    if (entry && entry->line)
      std::cout << "  " << (i + history_base) << "  " << entry->line << "\n";
  }
  return ShellStatus::Success;
}

} // namespace wolf
