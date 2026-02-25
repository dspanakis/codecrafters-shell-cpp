#pragma once

#include <string>
#include <vector>

extern std::string historyFileName;

void initialize_history_file(const std::string& historyFilePath = "");
bool load_history_from_path(const std::string& filePath);
bool write_history_to_path(const std::string& filePath);
bool append_history_to_path(const std::string& filePath);
char* read_by_line();
const std::vector<std::string>& get_shell_history();
