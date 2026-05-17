#include <iostream>
#include <string>
#include <vector>

class wolfShell {

public:
  static void run() {
    while (true) {
      std::cout << "$ ";
      std::string input;
      std::cin >> input;
      run_command(input);
    }
  }

private:
  static void run_command(std::string input) {
    std::vector<std::string> tokens;
    tokens = tokenize(input);

    if (tokens.empty()) {
      return;
    }

    std::string command = tokens[0];
    std::vector<std::string> args(tokens.begin() + 1, tokens.end());

    std::cout << command << ": command not found" << "\n";
  }
  static std::vector<std::string> tokenize(std::string input) {
    std::vector<std::string> tokens = {input};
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
