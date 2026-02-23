#include "path_utils.h"

#include <cstdlib>
#include <unistd.h>

#include "string_utils.h"

Result findExecutableCommand(const std::string& command) {
  const char* rawPath = std::getenv("PATH");
  if (rawPath == nullptr) {
    return Result::fail(command + ": not found");
  }

  const std::string pathEnv(rawPath);
  const auto paths = split(pathEnv, ':');
  for (const auto& path : paths) {
    const std::string fullPath = path + "/" + command;
    if (access(fullPath.c_str(), X_OK) == 0) {
      return Result::ok(fullPath);
    }
  }

  return Result::fail(command + ": not found");
}
