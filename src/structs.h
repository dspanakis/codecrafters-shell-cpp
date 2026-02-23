#pragma once

#include <string>
#include <utility>

enum class CommandType {
  Exit,
  Echo,
  Unknown,
  Type,
  Pwd,
  Executable,
  Cd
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
};