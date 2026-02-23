#include "parser.h"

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

  if (commandName == "pwd") {
    return {CommandType::Pwd, commandName, commandArgs};
  }

  if (commandName == "cd") {
    return {CommandType::Cd, commandName, commandArgs};
  }

  return {CommandType::Unknown, commandName, commandArgs};
}
