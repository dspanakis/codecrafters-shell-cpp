#include <iostream>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <set>
#include <vector>
#include "executor.h"
#include "io.h"
#include "parser.h"
#include <readline/readline.h>
#include <readline/history.h>

std::vector<std::string> getCommandCandidates() {
  std::set<std::string> uniqueCandidates = {"cd", "echo", "exit", "pwd", "type"};

  const char* rawPath = std::getenv("PATH");
  if (rawPath != nullptr) {
    std::string path = rawPath;
    std::size_t start = 0;

    while (start <= path.size()) {
      const std::size_t separator = path.find(':', start);
      const std::string dir = path.substr(start, separator == std::string::npos ? std::string::npos : separator - start);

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
  rl_attempted_completion_function = commandCompletion;
  rl_bind_key('\t', rl_complete);
  char* input = readline("$ ");
  return input;
}

int main() {
  // Flush after every std::cout / std:cerr
  std::cout << std::unitbuf;
  std::cerr << std::unitbuf;

  while (true) {
    char* res = read_by_line();

    // std::cout << "$ ";
    // std::string input = read();
    ParsedCommand command = parseCommand(res);
    free(res);
    Result result = executeCommand(command);
    if (!result.success) {
      std::cout << result.message << std::endl;
    }
  }

}
