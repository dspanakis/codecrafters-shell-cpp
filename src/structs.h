enum class CommandType {
  Exit,
  Echo,
  Unknown,
  Type
};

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

struct ParsedCommand {
  CommandType type;
  std::string name;
  std::string args;
};