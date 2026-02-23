#include "parser.h"
#include <cctype>
#include <sstream>
#include <vector>
#include "string_utils.h"

using std::string;
using std::vector;

vector<std::string> parseArgs(const std::string &str)
{
    vector<std::string> args;
    std::string current;
    bool inSingleQuotes = false;
    bool inDoubleQuotes = false;
    bool escapeNext = false;

    for (char ch : str)
    {
        // Handle escaped characters
        if (escapeNext)
        {
            current.push_back(ch);
            escapeNext = false;
            continue;
        }

        if (ch == '\\' && !inSingleQuotes)
        {
            escapeNext = true;
            continue;
        }

        if (ch == '\'' && !inDoubleQuotes)
        {
            inSingleQuotes = !inSingleQuotes;
            continue;
        }

        if (ch == '"' && !inSingleQuotes)
        {
            inDoubleQuotes = !inDoubleQuotes;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(ch)) && !inSingleQuotes && !inDoubleQuotes)
        {
            if (!current.empty())
            {
                args.push_back(current);
                current.clear();
            }
            continue;
        }

        current.push_back(ch);
    }

    if (!current.empty())
    {
        args.push_back(current);
    }

    return args;
}

ParsedCommand parseCommand(const std::string &input)
{
    const auto tokens = parseArgs(input);
    const auto commandName = tokens.empty() ? "" : tokens[0];
    const auto argsVector = tokens.empty() ? vector<std::string>{} : vector<std::string>(tokens.begin() + 1, tokens.end());
    const auto commandArgs = merge(argsVector, ' ');

    if (input == "exit")
    {
        return {CommandType::Exit, commandName, commandArgs, argsVector};
    }

    if (commandName == "echo")
    {
        return {CommandType::Echo, commandName, commandArgs, argsVector};
    }

    if (commandName == "type")
    {
        return {CommandType::Type, commandName, commandArgs, argsVector};
    }

    if (commandName == "pwd")
    {
        return {CommandType::Pwd, commandName, commandArgs, argsVector};
    }

    if (commandName == "cd")
    {
        return {CommandType::Cd, commandName, commandArgs, argsVector};
    }

    return {CommandType::Unknown, commandName, commandArgs, argsVector};
}
