#pragma once

#include "structs.h"

Result executeCommand(const ParsedCommand& command);
Result executePipeline(const ParsedPipeline& pipeline);
