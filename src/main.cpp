#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unistd.h>
#include "structs.h"

using std::cout;
using std::cin;
using std::getline;
using std::string;
using std::vector;
using std::endl;

string read() {
  string input;
  getline(cin, input);
  return input;
}

vector<string> split(const string& str, char delimiter) {
  vector<string> tokens;
  string token;
  std::istringstream tokenStream(str);
  while (std::getline(tokenStream, token, delimiter)) {
    tokens.push_back(token);
  }
  return tokens;
}

bool isBuiltinCommand(const string& command) {
  return command == "exit" || command == "echo" || command == "type";
}

string* findExecutableCommand(const string& command) {
  const string pathEnv = std::getenv("PATH");
  const auto paths = split(pathEnv, ':');
  for (const auto& path : paths) {
    const string fullPath = path + "/" + command;
    if (access(fullPath.c_str(), X_OK) == 0) {
      return new string(fullPath);
    }
  }
  return nullptr;
}

ParsedCommand parseCommand(const string& input) {
  std::size_t separator = input.find(' ');
  string commandName = separator == string::npos
                                ? input
                                : input.substr(0, separator);
  string commandArgs = separator == string::npos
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

ParseResult executeTypeCommand(const string& args) {
  ParsedCommand command = parseCommand(args);

  if (command.type != CommandType::Unknown) {
    cout << args << " is a shell builtin" << endl;
    return ParseResult::ok();
  }

  const string* executablePath = findExecutableCommand(command.name);
  if (executablePath) {
    cout << args << " is an executable command" << endl;
    delete executablePath;
    return ParseResult::ok();
  }
  return ParseResult::fail(command.name + ": command not found");
}

ParseResult executeCommand(const ParsedCommand& command) {
  switch (command.type) {
  case CommandType::Exit:
    std::exit(0);
  case CommandType::Echo:
    cout << command.args << endl;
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
