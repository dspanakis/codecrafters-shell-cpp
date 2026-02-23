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
    std::size_t separator = input.find(' ');
    // std::string commandName = separator == std::string::npos
    //                               ? input
    //                               : input.substr(0, separator);
    // std::string commandArgs = separator == std::string::npos
    //                               ? ""
    //                               : input.substr(separator + 1);

    const auto parsedArgsVector = parseArgs(input);
    const auto commandName = parsedArgsVector.empty() ? "" : parsedArgsVector[0];
    const auto argsVector = parsedArgsVector.empty() ? vector<std::string>{} : vector<std::string>(parsedArgsVector.begin() + 1, parsedArgsVector.end());
    const auto commandArgs = merge(argsVector, ' ');

    if (input == "exit")
    {
        return {CommandType::Exit, commandName, commandArgs, parsedArgsVector};
    }

    if (commandName == "echo")
    {
        return {CommandType::Echo, commandName, commandArgs, parsedArgsVector};
    }

    if (commandName == "type")
    {
        return {CommandType::Type, commandName, commandArgs, parsedArgsVector};
    }

    if (commandName == "pwd")
    {
        return {CommandType::Pwd, commandName, commandArgs, parsedArgsVector};
    }

    if (commandName == "cd")
    {
        return {CommandType::Cd, commandName, commandArgs, parsedArgsVector};
    }

    return {CommandType::Unknown, commandName, commandArgs, parsedArgsVector};
}
