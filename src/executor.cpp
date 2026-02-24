#include "executor.h"

#include <fcntl.h>
#include <cstdlib>
#include <iostream>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>

#include "parser.h"
#include "path_utils.h"

int getOpenFlags(const Redirection& redirection) {
  if (redirection.type == RedirectionType::WriteAppend) {
    return O_WRONLY | O_CREAT | O_APPEND;
  }

  return O_WRONLY | O_CREAT | O_TRUNC;
}

bool applyRedirections(const std::vector<Redirection>& redirections) {
  for (const auto& redirection : redirections) {
    const int fileDescriptor = open(redirection.target.c_str(), getOpenFlags(redirection), 0644);
    if (fileDescriptor < 0) {
      return false;
    }

    if (dup2(fileDescriptor, redirection.sourceFd) < 0) {
      close(fileDescriptor);
      return false;
    }

    close(fileDescriptor);
  }

  return true;
}

bool applyRedirectionsWithBackup(const std::vector<Redirection>& redirections,
                                 std::vector<std::pair<int, int>>& backups) {
  for (const auto& redirection : redirections) {
    const int backupFd = dup(redirection.sourceFd);
    if (backupFd < 0) {
      return false;
    }

    backups.push_back({redirection.sourceFd, backupFd});

    const int fileDescriptor = open(redirection.target.c_str(), getOpenFlags(redirection), 0644);
    if (fileDescriptor < 0) {
      return false;
    }

    if (dup2(fileDescriptor, redirection.sourceFd) < 0) {
      close(fileDescriptor);
      return false;
    }

    close(fileDescriptor);
  }

  return true;
}

void restoreRedirections(const std::vector<std::pair<int, int>>& backups) {
  for (auto it = backups.rbegin(); it != backups.rend(); ++it) {
    dup2(it->second, it->first);
    close(it->second);
  }
}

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
    if (!applyRedirections(command.redirections)) {
      std::exit(1);
    }

    execvp(command.name.c_str(), argv.data());
    std::exit(1);
  }

  int status = 0;
  if (waitpid(childPid, &status, 0) < 0) {
    return Result::fail("waitpid failed");
  }

  return Result::ok("");
}

Result executeBuiltinWithRedirection(const ParsedCommand& command, Result (*callback)()) {
  if (command.redirections.empty()) {
    return callback();
  }

  std::vector<std::pair<int, int>> backups;
  if (!applyRedirectionsWithBackup(command.redirections, backups)) {
    restoreRedirections(backups);
    return Result::fail("redirection failed");
  }

  Result result = callback();
  restoreRedirections(backups);
  return result;
}

Result executeBuiltinWithRedirection(const ParsedCommand& command,
                                     Result (*callback)(const std::string&),
                                     const std::string& args) {
  if (command.redirections.empty()) {
    return callback(args);
  }

  std::vector<std::pair<int, int>> backups;
  if (!applyRedirectionsWithBackup(command.redirections, backups)) {
    restoreRedirections(backups);
    return Result::fail("redirection failed");
  }

  Result result = callback(args);
  restoreRedirections(backups);
  return result;
}

Result executeBuiltinWithRedirection(const ParsedCommand& command,
                                     Result (*callback)(const std::vector<std::string>&),
                                     const std::vector<std::string>& args) {
  if (command.redirections.empty()) {
    return callback(args);
  }

  std::vector<std::pair<int, int>> backups;
  if (!applyRedirectionsWithBackup(command.redirections, backups)) {
    restoreRedirections(backups);
    return Result::fail("redirection failed");
  }

  Result result = callback(args);
  restoreRedirections(backups);
  return result;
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
    return executeBuiltinWithRedirection(command, executeEchoCommand, command.parsedArgsVector);
  case CommandType::Type:
    return executeBuiltinWithRedirection(command, executeTypeCommand, command.args);
  case CommandType::Pwd:
    return executeBuiltinWithRedirection(command, executePwdCommand);
  case CommandType::Cd:
    return executeBuiltinWithRedirection(command, executeCdCommand, command.args);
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
