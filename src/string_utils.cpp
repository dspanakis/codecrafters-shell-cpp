#include "string_utils.h"

#include <sstream>

std::vector<std::string> split(const std::string& str, char delimiter) {
  std::vector<std::string> tokens;
  std::string token;
  std::istringstream tokenStream(str);

  while (std::getline(tokenStream, token, delimiter)) {
    tokens.push_back(token);
  }

  return tokens;
}

std::string merge(const std::vector<std::string>& parts, char delimiter) {
  std::string result;
  for (size_t i = 0; i < parts.size(); ++i) {
    result += parts[i];
    if (i < parts.size() - 1) {
      result += delimiter;
    }
  }
  return result;
}