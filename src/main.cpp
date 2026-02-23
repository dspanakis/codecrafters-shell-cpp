#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>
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

Result findExecutableCommand(const string& command) {
  const string pathEnv = std::getenv("PATH");
  const auto paths = split(pathEnv, ':');
  for (const auto& path : paths) {
    const string fullPath = path + "/" + command;
    if (access(fullPath.c_str(), X_OK) == 0) {
      return Result::ok(fullPath);
    }
  }
  return Result::fail(command + ": not found");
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

  const auto executablePath = findExecutableCommand(commandName);
  if (executablePath.success) {
    return {CommandType::Executable, commandName, commandArgs};
  }

  return {CommandType::Unknown, commandName, commandArgs};
}

Result executeTypeCommand(const string& args) {
  ParsedCommand command = parseCommand(args);

  if (command.type != CommandType::Unknown && command.type != CommandType::Executable) {
    cout << args << " is a shell builtin" << endl;
    return Result::ok("");
  }

  const Result executablePath = findExecutableCommand(command.name);
  if (executablePath.success) {
    cout << args << " is " << executablePath.message << endl;
    return Result::ok("");
  }
  return Result::fail(command.name + ": not found");
}

Result executeExecutableCommand(const ParsedCommand& command) {
  vector<string> arguments;
  arguments.push_back(command.name);

  if (!command.args.empty()) {
    const auto splitArgs = split(command.args, ' ');
    for (const auto& arg : splitArgs) {
      if (!arg.empty()) {
        arguments.push_back(arg);
      }
    }
  }

  vector<char*> argv;
  argv.reserve(arguments.size() + 1);
  for (auto& argument : arguments) {
    argv.push_back(const_cast<char*>(argument.c_str()));
  }
  argv.push_back(nullptr);

  const pid_t childPid = fork();
  if (childPid < 0) {
    return Result::fail("fork failed");
  }

  if (childPid == 0) {
    execvp(command.name.c_str(), argv.data());
    std::exit(1);
  }

  int status = 0;
  if (waitpid(childPid, &status, 0) < 0) {
    return Result::fail("waitpid failed");
  }

  return Result::ok("");
}

Result executeCommand(const ParsedCommand& command) {
  switch (command.type) {
  case CommandType::Exit:
    std::exit(0);
  case CommandType::Echo:
    cout << command.args << endl;
    return Result::ok("");
  case CommandType::Type:
    return executeTypeCommand(command.args);
  case CommandType::Executable:
    return executeExecutableCommand(command);
  case CommandType::Unknown:
    return Result::fail(command.name + ": command not found");
  }

  return Result::ok("");
}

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
