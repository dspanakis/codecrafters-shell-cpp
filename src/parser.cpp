#include "parser.h"
#include <cctype>
#include <sstream>
#include <vector>
#include "string_utils.h"

using std::string;
using std::vector;

struct ParsedArguments {
    vector<std::string> args;
    vector<Redirection> redirections;
};

ParsedArguments extractRedirections(const vector<std::string>& rawArgs)
{
    ParsedArguments result;

    for (std::size_t index = 0; index < rawArgs.size(); index++)
    {
        const std::string& token = rawArgs[index];

        if (token == ">>" || token == "1>>")
        {
            if (index + 1 < rawArgs.size())
            {
                result.redirections.push_back({1, RedirectionType::WriteAppend, rawArgs[index + 1]});
                index++;
            }
            continue;
        }

        if (token == "2>>")
        {
            if (index + 1 < rawArgs.size())
            {
                result.redirections.push_back({2, RedirectionType::WriteAppend, rawArgs[index + 1]});
                index++;
            }
            continue;
        }

        if (token.rfind("1>>", 0) == 0 && token.size() > 3)
        {
            result.redirections.push_back({1, RedirectionType::WriteAppend, token.substr(3)});
            continue;
        }

        if (token.rfind("2>>", 0) == 0 && token.size() > 3)
        {
            result.redirections.push_back({2, RedirectionType::WriteAppend, token.substr(3)});
            continue;
        }

        if (token.rfind(">>", 0) == 0 && token.size() > 2)
        {
            result.redirections.push_back({1, RedirectionType::WriteAppend, token.substr(2)});
            continue;
        }

        if (token == ">" || token == "1>")
        {
            if (index + 1 < rawArgs.size())
            {
                result.redirections.push_back({1, RedirectionType::WriteTruncate, rawArgs[index + 1]});
                index++;
            }
            continue;
        }

        if (token == "2>")
        {
            if (index + 1 < rawArgs.size())
            {
                result.redirections.push_back({2, RedirectionType::WriteTruncate, rawArgs[index + 1]});
                index++;
            }
            continue;
        }

        if (token.rfind(">", 0) == 0 && token.size() > 1)
        {
            result.redirections.push_back({1, RedirectionType::WriteTruncate, token.substr(1)});
            continue;
        }

        if (token.rfind("1>", 0) == 0 && token.size() > 2)
        {
            result.redirections.push_back({1, RedirectionType::WriteTruncate, token.substr(2)});
            continue;
        }

        if (token.rfind("2>", 0) == 0 && token.size() > 2)
        {
            result.redirections.push_back({2, RedirectionType::WriteTruncate, token.substr(2)});
            continue;
        }

        result.args.push_back(token);
    }

    return result;
}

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
    const auto rawArgs = tokens.empty() ? vector<std::string>{} : vector<std::string>(tokens.begin() + 1, tokens.end());
    const ParsedArguments parsedArguments = extractRedirections(rawArgs);
    const auto commandArgs = merge(parsedArguments.args, ' ');

    if (input == "exit")
    {
        return {CommandType::Exit, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
    }

    if (commandName == "echo")
    {
        return {CommandType::Echo, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
    }

    if (commandName == "type")
    {
        return {CommandType::Type, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
    }

    if (commandName == "pwd")
    {
        return {CommandType::Pwd, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
    }

    if (commandName == "cd")
    {
        return {CommandType::Cd, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
    }

    return {CommandType::Unknown, commandName, commandArgs, parsedArguments.args, parsedArguments.redirections};
}
