#include <cstdlib>
#include <iostream>
#include <string>

std::string read() {
  std::string input;
  std::getline(std::cin, input);
  return input;
}

struct ParseResult {
  bool success;
  std::string error;

  static ParseResult ok() {
    return {true, ""};
  }

  static ParseResult fail(std::string message) {
    return {false, std::move(message)};
  }
};

enum class CommandType {
  Exit,
  Echo,
  Unknown,
  Type
};

struct ParsedCommand {
  CommandType type;
  std::string name;
  std::string args;
};

ParsedCommand parseCommand(const std::string& input) {
  std::size_t separator = input.find(' ');
  std::string commandName = separator == std::string::npos
                                ? input
                                : input.substr(0, separator);
  std::string commandArgs = separator == std::string::npos
                                ? ""
                                : input.substr(separator + 1);

  if (input == "exit") {
    return {CommandType::Exit, commandName, commandArgs};
  }

  if (commandName == "echo") {
    return {CommandType::Echo, commandName, commandArgs};
  }

  if (commandName == "type") {
    return {CommandType::Type, commandName, commandArgs};
  }

  return {CommandType::Unknown, commandName, commandArgs};
}

ParseResult executeTypeCommand(const std::string& args) {
  ParsedCommand command = parseCommand(args);
  if (command.type == CommandType::Unknown) {
    return ParseResult::fail(args + ": command not found");
  }
  std::cout << args << " is a " << (command.type == CommandType::Echo ? "shell builtin" : "unknown") << std::endl;
  return ParseResult::ok();
}

ParseResult executeCommand(const ParsedCommand& command) {
  switch (command.type) {
  case CommandType::Exit:
    std::exit(0);
  case CommandType::Echo:
    std::cout << command.args << std::endl;
    return ParseResult::ok();
  case CommandType::Type:
    return executeTypeCommand(command.args);
  case CommandType::Unknown:
    return ParseResult::fail(command.name + ": command not found");
  }

  return ParseResult::ok();
}

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true) {

    std::cout << "$ ";
    std::string input = read();

    ParsedCommand command = parseCommand(input);
    ParseResult result = executeCommand(command);
    if (!result.success) {
      std::cout << result.error << std::endl;
    }
  }

}
