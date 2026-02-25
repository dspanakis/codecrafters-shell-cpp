#pragma once

#include <string>

#include "structs.h"

ParsedCommand parseCommand(const std::string& input);
ParsedPipeline parsePipeline(const std::string& input);
