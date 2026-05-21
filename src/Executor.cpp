#include "Executor.hpp"
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include <vector>

namespace wolf {

int Executor::execute(const std::filesystem::path &command_path,
                      const std::vector<std::string> &args,
                      const std::vector<Redirect> &redirects) {
  pid_t pid = fork();
  if (pid == -1) {
    return -1;
  }

  if (pid == 0) {

    std::string program_name = command_path.filename().string();

    std::vector<const char *> argv;
    argv.reserve(args.size() + 2);
    argv.push_back(program_name.c_str());

    for (const auto &arg : args) {
      argv.push_back(arg.c_str());
    }
    argv.push_back(nullptr);

    for (const auto &redir : redirects) {
      int target_fd = static_cast<int>(redir.fd);
      int flags = O_WRONLY | O_CREAT |
                  (redir.mode == RedirectMode::Append ? O_APPEND : O_TRUNC);

      int fd = open(redir.path.c_str(), flags, 0644);
      if (fd < 0)
        _exit(1);

      dup2(fd, target_fd);
      close(fd);
    }

    execvp(command_path.c_str(), const_cast<char *const *>(argv.data()));

    std::perror(command_path.c_str());
    _exit(127);
  }

  int status;
  if (waitpid(pid, &status, 0) == -1)
    return -1;
  if (WIFEXITED(status))
    return WEXITSTATUS(status);
  if (WIFSIGNALED(status))
    return 128 + WTERMSIG(status);
  return -1;
}
} // namespace wolf
