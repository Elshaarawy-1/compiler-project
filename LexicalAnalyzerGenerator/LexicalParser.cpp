#ifndef REGEX_PARSER_H
#define REGEX_PARSER_H

#include <string>
#include <vector>
#include <unordered_map>
#include <fstream>
#include <sstream>
#include <stack>
#include <cctype>
#include "NFA.cpp"
#include "PostfixConverter.cpp"
#include "RegexToNfaConverter.cpp"
#include "utils/StringUtils.cpp"
#include "NfaToDfaConverter.cpp"
#include "DFASerializer.cpp"

/**
 * @class LexicalParser
 * @brief Parses regex definition files and converts them to NFAs
 *
 * This class reads a regex specification file containing:
 * - Keywords enclosed in {}
 * - Punctuations enclosed in []
 * - Regular definitions (name = expression)
 * - Regular expressions (name : expression)
 *
 * It converts all definitions and expressions to postfix notation,
 * then builds a combined NFA that recognizes all patterns.
 * 
 * Supports DFA caching for faster subsequent runs with the same rules.
 */
class LexicalParser
{
private:
    std::string keywords_;
    std::string punctuations_;
    PostfixConverter postfixConverter_;
    std::ifstream inputStream_;

    std::vector<std::string> orderedDefinitions_;
    std::unordered_map<std::string, std::string> postfixExpressions_;
    std::unordered_map<std::string, std::string> postfixDefinitions_;

    // Priority system for token recognition
    static constexpr int KEYWORD_PRIORITY = 0;
    static constexpr int PUNCTUATION_PRIORITY = 1;
    static constexpr int EXPRESSION_START_PRIORITY = 2;

    int currentPriority_;
    std::unordered_map<std::string, int> tokenPriorities_;

public:
    LexicalParser() : currentPriority_(EXPRESSION_START_PRIORITY) {}

    std::unordered_map<std::string, int> getTokenPriorities() const
    {
        return tokenPriorities_;
    }

    /**
     * @brief Parses a regex specification file and builds a combined NFA
     * @param filename Path to the regex specification file
     * @return Complete NFA recognizing all defined patterns
     *
     * File format:
     * - {keyword1 keyword2 ...} for keywords
     * - [punct1 punct2 ...] for punctuations
     * - name = expression for regular definitions
     * - name : expression for regular expressions (token patterns)
     */
    NFA parseRegexFile(const std::string &filename)
    {
        inputStream_.open(filename);
        if (!inputStream_.is_open())
            throw std::runtime_error("Failed to open file: " + filename);

        std::string currentLine;
        while (std::getline(inputStream_, currentLine))
            processLine(currentLine);

        inputStream_.close();

        // Convert all parsed data to NFA
        RegexToNfaConverter converter(
            postfixExpressions_,
            postfixDefinitions_,
            orderedDefinitions_,
            keywords_,
            punctuations_);

        return converter.getCompleteNfa();
    }

    /**
     * @brief Creates a minimal DFA from a given NFA
     * @param nfa NFA from which the DFA is created
     * @return Minimal DFA
     */
    DFA generateDfa(NFA nfa)
    {
        NfaToDfaConverter converter(nfa, tokenPriorities_);

        return converter.getMinimalDfa();
    }

    /**
     * @brief Checks if a valid cached DFA exists for the given rules file
     * @param rulesFile Path to the lexical rules file
     * @return true if valid cache exists
     */
    bool hasCachedDFA(const std::string& rulesFile) const
    {
        return DFASerializer::hasCachedDFA(rulesFile);
    }

    /**
     * @brief Loads a cached DFA from disk
     * @param rulesFile Path to the lexical rules file
     * @return The cached minimal DFA
     */
    DFA loadCachedDFA(const std::string& rulesFile)
    {
        DFA dfa = DFASerializer::loadDFA(rulesFile, tokenPriorities_);
        return dfa;
    }

    /**
     * @brief Saves a DFA to cache
     * @param dfa The DFA to cache
     * @param rulesFile Path to the lexical rules file
     * @return true if save was successful
     */
    bool saveDFAToCache(const DFA& dfa, const std::string& rulesFile)
    {
        return DFASerializer::saveDFA(dfa, rulesFile, tokenPriorities_);
    }

    /**
     * @brief Generates DFA with caching support - loads from cache if available, otherwise generates and caches
     * @param rulesFile Path to the lexical rules file
     * @param forceRegenerate If true, ignores cache and regenerates DFA
     * @return Minimal DFA (either from cache or freshly generated)
     */
    DFA generateDFAWithCache(const std::string& rulesFile, bool forceRegenerate = false)
    {
        // Check cache first (unless force regenerate)
        if (!forceRegenerate && hasCachedDFA(rulesFile))
        {
            std::cout << "[CACHE] Loading DFA from cache...\n";
            return loadCachedDFA(rulesFile);
        }

        // Generate fresh DFA
        std::cout << "[CACHE] No valid cache found, generating DFA...\n";
        NFA nfa = parseRegexFile(rulesFile);
        DFA minimalDfa = generateDfa(nfa);

        // Save to cache for future runs
        if (saveDFAToCache(minimalDfa, rulesFile))
        {
            std::cout << "[CACHE] DFA saved to cache: " << DFASerializer::getCacheFilePath(rulesFile) << "\n";
        }

        return minimalDfa;
    }

private:
    void processLine(std::string &line)
    {
        if (line.empty())
            return;

        // Handle keywords
        if (line[0] == '{')
            parseKeywords(line);
        // Handle punctuations
        else if (line[0] == '[')
            parsePunctuations(line);
        // Handle regular definitions and expressions
        else
            parseDefinitionOrExpression(line);
    }

    void parseKeywords(const std::string &line)
    {
        std::string content = extractBracketedContent(line);
        std::vector<std::string> keywordList = StringUtils::split(content, " ");

        // Assign priority to each keyword
        for (const std::string &keyword : keywordList)
        {
            tokenPriorities_[keyword] = KEYWORD_PRIORITY;
            appendToken(keywords_, keyword);
        }
    }

    void parsePunctuations(const std::string &line)
    {
        std::string content = extractBracketedContent(line);
        std::vector<std::string> punctuationList = StringUtils::split(content, " ");

        // Assign priority to each punctuation
        for (const std::string &punctuation : punctuationList)
        {
            tokenPriorities_[punctuation] = PUNCTUATION_PRIORITY;
            appendToken(punctuations_, punctuation);
        }
    }

    std::string extractBracketedContent(const std::string &line) const
    {
        if (line.length() < 2)
            return "";
        return line.substr(1, line.length() - 2);
    }

    void appendToken(std::string &tokenString, const std::string &token) const
    {
        if (!tokenString.empty() && tokenString.back() != ' ')
            tokenString += ' ';
        tokenString += token;
    }

    void parseDefinitionOrExpression(std::string &line)
    {
        // Preprocess the line
        line = normalizeSpaces(line);
        line = expandCharacterRanges(line);

        // Split into name, expression, and separator
        std::vector<std::string> parts = splitByDelimiter(line);

        if (parts.size() != 3)
            return; // Invalid format

        const std::string &name = parts[0];
        const std::string &expression = parts[1];
        const std::string &delimiter = parts[2];

        // Convert to postfix notation
        std::string postfixExpression = postfixConverter_.convert(expression);

        // Store based on delimiter type
        if (delimiter == ":")
        {
            // Regular expression (token pattern)
            postfixExpressions_[name] = postfixExpression;
            tokenPriorities_[name] = currentPriority_++;
        }
        else if (delimiter == "=")
        {
            // Regular definition
            orderedDefinitions_.push_back(name);
            postfixDefinitions_[name] = postfixExpression;
        }
    }

    static std::string normalizeSpaces(const std::string &expression)
    {
        std::string result;
        bool afterAssignOrColon = false;
        bool beforeEquals = false;

        for (size_t i = 0; i < expression.length(); ++i)
        {
            char current = expression[i];

            if (current == ' ')
            {
                // Skip spaces at start or end
                if (i == 0 || i == expression.length() - 1)
                {
                    continue;
                }

                char before = expression[i - 1];
                char after = expression[i + 1];

                // Optional space cases (skip the space)
                bool optionalBefore = (before == '-' || before == '|' || before == '(' ||
                                       (!afterAssignOrColon && (before == '=' || before == ':')));

                bool optionalAfter = (after == '-' || after == '|' || after == '+' ||
                                      after == '*' || after == ')' ||
                                      (!beforeEquals && after == '='));

                if (optionalBefore)
                {
                    afterAssignOrColon = true;
                    continue;
                }

                if (optionalAfter)
                {
                    beforeEquals = true;
                    continue;
                }

                // Concatenation space - replace with '%' operator
                result += '%';
            }
            else
            {
                result += current;
            }
        }

        return result;
    }

    /**
     * @brief Expands character ranges like a-z into a|b|c|...|z
     * @param expression The expression to expand
     * @return Expression with expanded ranges
     *
     * Recognizes patterns like:
     * - a-z -> a|b|c|...|z
     * - A-Z -> A|B|C|...|Z
     * - 0-9 -> 0|1|2|...|9
     */
    static std::string expandCharacterRanges(const std::string &expression)
    {
        std::string expanded;
        size_t i = 0;

        while (i < expression.length())
        {
            // Check for character range pattern: X-Y
            if (i + 2 < expression.length() && expression[i + 1] == '-')
            {
                char start = expression[i];
                char end = expression[i + 2];

                // Validate that both are alphanumeric
                if (std::isalnum(start) && std::isalnum(end) && start <= end)
                {
                    // Expand the range
                    bool first = true;
                    for (char ch = start; ch <= end; ++ch)
                    {
                        if (!first)
                            expanded += '|';
                        expanded += ch;
                        first = false;
                    }
                    i += 3; // Skip past the range (e.g., a-z)
                }
                else
                {
                    // Not a valid range, keep as-is
                    expanded += expression[i++];
                }
            }
            else
            {
                expanded += expression[i++];
            }
        }

        return expanded;
    }

    static std::vector<std::string> splitByDelimiter(const std::string &line)
    {
        std::vector<std::string> result(3);

        for (size_t i = 0; i < line.size(); ++i)
        {
            if (line[i] == '=' || line[i] == ':')
            {
                result[0] = line.substr(0, i);  // Name
                result[1] = line.substr(i + 1); // Expression
                result[2] = line[i];            // Delimiter
                break;
            }
        }

        return result;
    }
};

#endif // REGEX_PARSER_H