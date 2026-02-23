#include <iostream>
#include "executor.h"
#include "io.h"
#include "parser.h"

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true) {

    std::cout << "$ ";
    std::string input = read();

    ParsedCommand command = parseCommand(input);
    Result result = executeCommand(command);
    if (!result.success) {
      std::cout << result.message << std::endl;
    }
  }

}
