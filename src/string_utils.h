#pragma once

#include <string>
#include <vector>

std::vector<std::string> split(const std::string& str, char delimiter);
std::string merge(const std::vector<std::string>& parts, char delimiter);