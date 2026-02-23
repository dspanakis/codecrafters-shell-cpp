#include <iostream>
#include <string>

std::string read() {
  std::string input;
  std::getline(std::cin, input);
  return input;
}

struct ParseResult {
  bool success;
  std::string* error;
};

ParseResult parse(std::string input) {
  if (input == "exit") {
    exit(0);
  }

  std::string firstWord = input.substr(0, input.find(' '));
  std::string rest = input.substr(input.find(' ') + 1);
  if (firstWord == "echo") {
    std::cout << rest << std::endl;
    return {true, nullptr};
  }
  return {false, new std::string(firstWord + ": command not found")};
}

int main() {
  // flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true) {

    std::cout << "$ ";
    std::string input = read();

    ParseResult result = parse(input);
    if (!result.success) {
      std::cout << *(result.error) << std::endl;
      delete result.error;
    }
  }

}
