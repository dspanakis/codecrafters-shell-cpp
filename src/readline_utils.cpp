#include "readline_utils.h"

#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <set>
#include <string>
#include <vector>

#include <readline/history.h>
#include <readline/readline.h>

std::vector<std::string> shellHistory;

std::vector<std::string> getCommandCandidates() {
  std::set<std::string> uniqueCandidates = {"cd", "echo", "exit", "history", "pwd", "type"};

  const char* rawPath = std::getenv("PATH");
  if (rawPath != nullptr) {
    std::string path = rawPath;
    std::size_t start = 0;

    while (start <= path.size()) {
      const std::size_t separator = path.find(':', start);
      const std::string dir =
          path.substr(start, separator == std::string::npos ? std::string::npos : separator - start);

      if (!dir.empty()) {
        DIR* dirHandle = opendir(dir.c_str());
        if (dirHandle != nullptr) {
          dirent* entry = nullptr;
          while ((entry = readdir(dirHandle)) != nullptr) {
            const std::string name = entry->d_name;
            if (name != "." && name != "..") {
              uniqueCandidates.insert(name);
            }
          }
          closedir(dirHandle);
        }
      }

      if (separator == std::string::npos) {
        break;
      }
      start = separator + 1;
    }
  }

  return std::vector<std::string>(uniqueCandidates.begin(), uniqueCandidates.end());
}

char* commandGenerator(const char* text, int state) {
  static std::vector<std::string> candidates;
  static std::size_t index = 0;

  if (state == 0) {
    candidates = getCommandCandidates();
    index = 0;
  }

  while (index < candidates.size()) {
    const std::string& candidate = candidates[index++];
    if (candidate.rfind(text, 0) == 0) {
      return strdup(candidate.c_str());
    }
  }

  return nullptr;
}

char** commandCompletion(const char* text, int start, int end) {
  (void)end;
  if (start != 0) {
    return nullptr;
  }

  return rl_completion_matches(text, commandGenerator);
}

char* read_by_line() {
  static bool initialized = false;
  if (!initialized) {
    using_history();
    initialized = true;
  }

  rl_attempted_completion_function = commandCompletion;
  rl_bind_key('\t', rl_complete);
  char* input = readline("$ ");
  if (input != nullptr && input[0] != '\0') {
    shellHistory.push_back(input);
    add_history(input);
  }
  return input;
}

const std::vector<std::string>& get_shell_history() {
  return shellHistory;
}
