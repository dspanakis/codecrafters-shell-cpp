#include "executor.h"

#include <cstdlib>
#include <iostream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>

#include "parser.h"
#include "path_utils.h"

Result executeTypeCommand(const std::string& args) {
  ParsedCommand command = parseCommand(args);

  if (command.type != CommandType::Unknown) {
    std::cout << args << " is a shell builtin" << std::endl;
    return Result::ok("");
  }

  const Result executablePath = findExecutableCommand(command.name);
  if (executablePath.success) {
    std::cout << args << " is " << executablePath.message << std::endl;
    return Result::ok("");
  }

  return Result::fail(command.name + ": not found");
}

Result executePwdCommand() {
  char currentDirectory[4096];
  if (getcwd(currentDirectory, sizeof(currentDirectory)) == nullptr) {
    return Result::fail("pwd failed");
  }

  std::cout << currentDirectory << std::endl;
  return Result::ok(currentDirectory);
}

Result executeExecutableCommand(const ParsedCommand& command) {
  std::vector<std::string> arguments;
  arguments.push_back(command.name);

  for (const auto& arg : command.parsedArgsVector) {
    arguments.push_back(arg);
  }

  std::vector<char*> argv;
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

Result executeCdCommand(const std::string& args) {
  if (args.empty()) {
    return Result::fail("cd: missing argument");
  }

  if (args == "~") {
    const char* homeDir = std::getenv("HOME");
    if (homeDir == nullptr) {
      return Result::fail("cd: HOME environment variable not set");
    }
    return executeCdCommand(homeDir);
  }

  if (chdir(args.c_str()) != 0) {
    return Result::fail("cd: " + args + ": No such file or directory");
  }

  return Result::ok("");
}

Result executeEchoCommand(const std::vector<std::string>& args) {
  for (std::size_t i = 0; i < args.size(); i++) {
    if (i > 0) {
      std::cout << " ";
    }
    std::cout << args[i];
  }
  std::cout << std::endl;
  return Result::ok("");
}

Result executeCommand(const ParsedCommand& command) {
  switch (command.type) {
  case CommandType::Exit:
    std::exit(0);
  case CommandType::Echo:
    return executeEchoCommand(command.parsedArgsVector);
  case CommandType::Type:
    return executeTypeCommand(command.args);
  case CommandType::Pwd:
    return executePwdCommand();
  case CommandType::Cd:
    return executeCdCommand(command.args);
  case CommandType::Executable:
    return executeExecutableCommand(command);
  case CommandType::Unknown: {
    const Result executablePath = findExecutableCommand(command.name);
    if (executablePath.success) {
      ParsedCommand executableCommand = command;
      executableCommand.type = CommandType::Executable;
      return executeExecutableCommand(executableCommand);
    }

    return Result::fail(command.name + ": command not found");
  }
  }

  return Result::ok("");
}
