#include "executor.h"

#include <fcntl.h>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <unistd.h>
#include <sys/wait.h>

#include "parser.h"
#include "path_utils.h"
#include "readline_utils.h"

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

Result executeExternalInCurrentProcess(const ParsedCommand& command) {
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

  execvp(command.name.c_str(), argv.data());
  return Result::fail(command.name + ": command not found");
}

Result executeExecutableCommand(const ParsedCommand& command) {
  const pid_t childPid = fork();
  if (childPid < 0) {
    return Result::fail("fork failed");
  }

  if (childPid == 0) {
    if (!applyRedirections(command.redirections)) {
      std::exit(1);
    }

    const Result result = executeExternalInCurrentProcess(command);
    std::exit(result.success ? 0 : 1);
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

bool isNumeric(const std::string& value) {
  if (value.empty()) {
    return false;
  }

  for (char ch : value) {
    if (ch < '0' || ch > '9') {
      return false;
    }
  }

  return true;
}

Result executeHistoryCommand(const std::vector<std::string>& args) {
  if (args.size() == 2 && args[0] == "-r") {
    if (!load_history_from_path(args[1])) {
      return Result::fail("history: unable to read history file");
    }
    return Result::ok("");
  }

  if (args.size() == 2 && args[0] == "-w") {
    if (!write_history_to_path(args[1])) {
      return Result::fail("history: unable to write history file");
    }
    return Result::ok("");
  }

  if (args.size() == 2 && args[0] == "-a") {
    if (!append_history_to_path(args[1])) {
      return Result::fail("history: unable to append history file");
    }
    return Result::ok("");
  }

  const std::vector<std::string>& history = get_shell_history();
  if (history.empty()) {
    return Result::ok("");
  }

  int count = static_cast<int>(history.size());
  int startIndex = 0;

  if (!args.empty()) {
    if (args.size() > 1 || !isNumeric(args[0])) {
      return Result::fail("history: invalid argument");
    }

    const int requested = std::stoi(args[0]);
    if (requested < count) {
      startIndex = count - requested;
    }
  }

  for (int index = startIndex; index < count; index++) {
    std::cout << std::setw(5) << index + 1 << "  " << history[index] << std::endl;
  }

  return Result::ok("");
}

Result resolveCommand(const ParsedCommand& command, ParsedCommand& resolvedCommand) {
  if (command.type != CommandType::Unknown) {
    resolvedCommand = command;
    return Result::ok("");
  }

  const Result executablePath = findExecutableCommand(command.name);
  if (!executablePath.success) {
    return Result::fail(command.name + ": command not found");
  }

  resolvedCommand = command;
  resolvedCommand.type = CommandType::Executable;
  return Result::ok("");
}

Result executeResolvedCommand(const ParsedCommand& command, bool runExecutableInCurrentProcess) {
  switch (command.type) {
  case CommandType::Exit:
    std::exit(0);
  case CommandType::Echo:
    return executeBuiltinWithRedirection(command, executeEchoCommand, command.parsedArgsVector);
  case CommandType::History:
    return executeBuiltinWithRedirection(command, executeHistoryCommand, command.parsedArgsVector);
  case CommandType::Type:
    return executeBuiltinWithRedirection(command, executeTypeCommand, command.args);
  case CommandType::Pwd:
    return executeBuiltinWithRedirection(command, executePwdCommand);
  case CommandType::Cd:
    return executeBuiltinWithRedirection(command, executeCdCommand, command.args);
  case CommandType::Executable:
    if (runExecutableInCurrentProcess) {
      if (!applyRedirections(command.redirections)) {
        return Result::fail("redirection failed");
      }
      return executeExternalInCurrentProcess(command);
    }
    return executeExecutableCommand(command);
  case CommandType::Unknown:
    return Result::fail(command.name + ": command not found");
  }

  return Result::ok("");
}

Result executeCommandInChild(const ParsedCommand& command) {
  ParsedCommand resolvedCommand;
  const Result resolutionResult = resolveCommand(command, resolvedCommand);
  if (!resolutionResult.success) {
    return resolutionResult;
  }

  return executeResolvedCommand(resolvedCommand, true);
}

Result executeCommand(const ParsedCommand& command) {
  ParsedCommand resolvedCommand;
  const Result resolutionResult = resolveCommand(command, resolvedCommand);
  if (!resolutionResult.success) {
    return resolutionResult;
  }

  return executeResolvedCommand(resolvedCommand, false);
}

Result executePipeline(const ParsedPipeline& pipeline) {
  if (pipeline.commands.empty()) {
    return Result::ok("");
  }

  if (pipeline.commands.size() == 1) {
    return executeCommand(pipeline.commands[0]);
  }

  for (const auto& command : pipeline.commands) {
    if (command.name.empty()) {
      return Result::fail("invalid null command");
    }

    if (command.type == CommandType::Unknown) {
      const Result executablePath = findExecutableCommand(command.name);
      if (!executablePath.success) {
        return Result::fail(command.name + ": command not found");
      }
    }
  }

  std::vector<pid_t> childPids;
  childPids.reserve(pipeline.commands.size());

  int previousReadFd = -1;
  for (std::size_t index = 0; index < pipeline.commands.size(); index++) {
    int pipeFds[2] = {-1, -1};
    const bool hasNext = index + 1 < pipeline.commands.size();
    if (hasNext && pipe(pipeFds) < 0) {
      if (previousReadFd != -1) {
        close(previousReadFd);
      }
      return Result::fail("pipe failed");
    }

    const pid_t childPid = fork();
    if (childPid < 0) {
      if (previousReadFd != -1) {
        close(previousReadFd);
      }
      if (hasNext) {
        close(pipeFds[0]);
        close(pipeFds[1]);
      }
      return Result::fail("fork failed");
    }

    if (childPid == 0) {
      if (previousReadFd != -1 && dup2(previousReadFd, STDIN_FILENO) < 0) {
        std::exit(1);
      }

      if (hasNext && dup2(pipeFds[1], STDOUT_FILENO) < 0) {
        std::exit(1);
      }

      if (previousReadFd != -1) {
        close(previousReadFd);
      }
      if (hasNext) {
        close(pipeFds[0]);
        close(pipeFds[1]);
      }

      const Result result = executeCommandInChild(pipeline.commands[index]);
      if (!result.success) {
        std::cout << result.message << std::endl;
      }
      std::exit(result.success ? 0 : 1);
    }

    childPids.push_back(childPid);

    if (previousReadFd != -1) {
      close(previousReadFd);
    }

    if (hasNext) {
      close(pipeFds[1]);
      previousReadFd = pipeFds[0];
    }
  }

  if (previousReadFd != -1) {
    close(previousReadFd);
  }

  for (const pid_t childPid : childPids) {
    int status = 0;
    if (waitpid(childPid, &status, 0) < 0) {
      return Result::fail("waitpid failed");
    }
  }

  return Result::ok("");
}
