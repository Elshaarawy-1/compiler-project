#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

class StringUtils
{
public:
    static std::vector<std::string> split(const std::string &input,
                                          const std::string &delimiter)
    {
        std::vector<std::string> result;

        // Handle empty delimiter case
        if (delimiter.empty())
        {
            result.push_back(input);
            return result;
        }

        size_t start = 0;
        size_t end = input.find(delimiter);

        // Find and extract all tokens
        while (end != std::string::npos)
        {
            // Only add non-empty substrings
            if (end != start)
                result.push_back(input.substr(start, end - start));

            start = end + delimiter.length();
            end = input.find(delimiter, start);
        }

        // Add the last token if it exists
        if (start < input.length())
            result.push_back(input.substr(start));

        return result;
    }
};

#endif // UTILS_H