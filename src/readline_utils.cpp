#include "readline_utils.h"

#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#include <readline/history.h>
#include <readline/readline.h>

std::vector<std::string> shellHistory;
std::string historyPath;
std::string historyFileName = ".custom_shell_history";
std::size_t persistedHistoryCount = 0;

std::string expandUserPath(const std::string& path) {
  if (path.empty() || path[0] != '~') {
    return path;
  }

  const char* home = std::getenv("HOME");
  if (home == nullptr || home[0] == '\0') {
    return path;
  }

  if (path == "~") {
    return std::string(home);
  }

  if (path.size() > 1 && path[1] == '/') {
    return std::string(home) + path.substr(1);
  }

  return path;
}

std::string getDefaultHistoryPath() {
  const char* home = std::getenv("HOME");
  if (home != nullptr && home[0] != '\0') {
    return std::string(home) + "/" + historyFileName;
  }

  return historyFileName;
}

void loadHistoryFromFile(const std::string& filePath) {
  std::ifstream input(filePath);
  if (!input.is_open()) {
    return;
  }

  std::string line;
  while (std::getline(input, line)) {
    if (line.empty()) {
      continue;
    }

    shellHistory.push_back(line);
    add_history(line.c_str());
  }
}

std::string getHistoryPathFromEnvironment() {
  const char* histfile = std::getenv("HISTFILE");
  if (histfile == nullptr || histfile[0] == '\0') {
    return "";
  }

  return expandUserPath(histfile);
}

bool load_history_from_path(const std::string& filePath) {
  std::ifstream input(expandUserPath(filePath));
  if (!input.is_open()) {
    return false;
  }

  std::string line;
  while (std::getline(input, line)) {
    if (line.empty()) {
      continue;
    }

    shellHistory.push_back(line);
    add_history(line.c_str());
  }

  persistedHistoryCount = shellHistory.size();

  return true;
}

bool write_history_to_path(const std::string& filePath) {
  const std::string resolvedPath = expandUserPath(filePath);
  std::ofstream output(resolvedPath, std::ios::trunc);
  if (!output.is_open()) {
    return false;
  }

  for (const auto& entry : shellHistory) {
    output << entry << '\n';
  }

  persistedHistoryCount = shellHistory.size();

  return true;
}

bool append_history_to_path(const std::string& filePath) {
  const std::string resolvedPath = expandUserPath(filePath);
  std::ofstream output(resolvedPath, std::ios::app);
  if (!output.is_open()) {
    return false;
  }

  if (persistedHistoryCount > shellHistory.size()) {
    persistedHistoryCount = shellHistory.size();
  }

  for (std::size_t index = persistedHistoryCount; index < shellHistory.size(); index++) {
    output << shellHistory[index] << '\n';
  }

  persistedHistoryCount = shellHistory.size();

  return true;
}

void appendHistoryToFile(const std::string& line) {
  if (historyPath.empty()) {
    return;
  }

  std::ofstream output(historyPath, std::ios::app);
  if (!output.is_open()) {
    return;
  }

  output << line << '\n';
}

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

    if (historyPath.empty()) {
      historyPath = getDefaultHistoryPath();
    }

    load_history_from_path(historyPath);
  }

  rl_attempted_completion_function = commandCompletion;
  rl_bind_key('\t', rl_complete);
  char* input = readline("$ ");
  if (input != nullptr && input[0] != '\0') {
    shellHistory.push_back(input);
    add_history(input);
    appendHistoryToFile(input);
  }
  return input;
}

void initialize_history_file(const std::string& historyFilePath) {
  if (historyFilePath.empty()) {
    const std::string envHistoryPath = getHistoryPathFromEnvironment();
    if (!envHistoryPath.empty()) {
      historyPath = envHistoryPath;
      return;
    }

    historyPath = getDefaultHistoryPath();
    return;
  }

  historyPath = expandUserPath(historyFilePath);
}

const std::vector<std::string>& get_shell_history() {
  return shellHistory;
}
