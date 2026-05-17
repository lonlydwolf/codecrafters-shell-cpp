#include <iostream>
#include <string>
#include <vector>

constexpr int REPL_EXIT = -1;
constexpr int SUCCESS = 0;
constexpr int NOT_FOUND = 127;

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
};

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  wolfShell shell;
  shell.run();
}
