#pragma once

#include <string>
#include <utility>
#include <vector>

enum class CommandType {
  Exit,
  Echo,
  History,
  Unknown,
  Type,
  Pwd,
  Executable,
  Cd
};

enum class RedirectionType {
  WriteTruncate,
  WriteAppend
};

struct Redirection {
  int sourceFd;
  RedirectionType type;
  std::string target;
};

struct Result {
  bool success;
  std::string message;

  static Result ok(std::string message) {
    return {true, std::move(message)};
  }

  static Result fail(std::string message) {
    return {false, std::move(message)};
  }
};

struct ParsedCommand {
  CommandType type;
  std::string name;
  std::string args;
  std::vector<std::string> parsedArgsVector;
  std::vector<Redirection> redirections;
};

struct ParsedPipeline {
  std::vector<ParsedCommand> commands;
};