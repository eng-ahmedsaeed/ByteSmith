#ifndef TOKEN_READER_H
#define TOKEN_READER_H

#include <cctype>
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include "Tokens/Tokens.h"

/**
 * @brief Pairs a Tokens object with its 1-based source line number for error reporting.
 */
struct IndexedToken {
    Tokens token;
    int lineNumber = -1;
};

/**
 * @brief Result of reading and validating a (tokenvalue, tokentype) list.
 */
struct TokenReadResult {
    bool ok = false;
    std::string errorMessage;
    int errorLine = -1;
    std::vector<IndexedToken> tokens;
};

namespace TokenReaderDetail {

inline std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

inline const std::unordered_map<std::string, TokenLibrary::TokenType>& tokenTypeMap() {
    static const std::unordered_map<std::string, TokenLibrary::TokenType> map = {
        {"SEMICOLON",     TokenLibrary::TokenType::SEMICOLON},
        {"IF",            TokenLibrary::TokenType::IF},
        {"THEN",          TokenLibrary::TokenType::THEN},
        {"END",           TokenLibrary::TokenType::END},
        {"ELSE",          TokenLibrary::TokenType::ELSE},
        {"REPEAT",        TokenLibrary::TokenType::REPEAT},
        {"UNTIL",         TokenLibrary::TokenType::UNTIL},
        {"IDENTIFIER",    TokenLibrary::TokenType::IDENTIFIER},
        {"ASSIGN",        TokenLibrary::TokenType::ASSIGN},
        {"READ",          TokenLibrary::TokenType::READ},
        {"WRITE",         TokenLibrary::TokenType::WRITE},
        {"LESSTHAN",      TokenLibrary::TokenType::LESSTHAN},
        {"EQUAL",         TokenLibrary::TokenType::EQUAL},
        {"PLUS",          TokenLibrary::TokenType::PLUS},
        {"MINUS",         TokenLibrary::TokenType::MINUS},
        {"MULT",          TokenLibrary::TokenType::MULT},
        {"DIV",           TokenLibrary::TokenType::DIV},
        {"OPENBRACKET",   TokenLibrary::TokenType::OPENBRACKET},
        {"CLOSEDBRACKET", TokenLibrary::TokenType::CLOSEDBRACKET},
        {"NUMBER",        TokenLibrary::TokenType::NUMBER}
    };
    return map;
}

} // namespace TokenReaderDetail

/**
 * @brief Converts an exact uppercase TINY token type string into TokenType.
 * @return true if valid, false otherwise (case-sensitive).
 */
inline bool stringToTokenType(const std::string& typeStr, TokenLibrary::TokenType& outType) {
    const auto& map = TokenReaderDetail::tokenTypeMap();
    auto it = map.find(typeStr);
    if (it == map.end()) {
        return false;
    }
    outType = it->second;
    return true;
}

/**
 * @brief Returns the uppercase string name for a TokenType.
 */
inline std::string tokenTypeToName(TokenLibrary::TokenType type) {
    switch (type) {
    case TokenLibrary::TokenType::SEMICOLON:     return "SEMICOLON";
    case TokenLibrary::TokenType::IF:            return "IF";
    case TokenLibrary::TokenType::THEN:          return "THEN";
    case TokenLibrary::TokenType::END:           return "END";
    case TokenLibrary::TokenType::ELSE:          return "ELSE";
    case TokenLibrary::TokenType::REPEAT:        return "REPEAT";
    case TokenLibrary::TokenType::UNTIL:         return "UNTIL";
    case TokenLibrary::TokenType::IDENTIFIER:    return "IDENTIFIER";
    case TokenLibrary::TokenType::ASSIGN:        return "ASSIGN";
    case TokenLibrary::TokenType::READ:          return "READ";
    case TokenLibrary::TokenType::WRITE:         return "WRITE";
    case TokenLibrary::TokenType::LESSTHAN:      return "LESSTHAN";
    case TokenLibrary::TokenType::EQUAL:         return "EQUAL";
    case TokenLibrary::TokenType::PLUS:          return "PLUS";
    case TokenLibrary::TokenType::MINUS:         return "MINUS";
    case TokenLibrary::TokenType::MULT:          return "MULT";
    case TokenLibrary::TokenType::DIV:           return "DIV";
    case TokenLibrary::TokenType::OPENBRACKET:   return "OPENBRACKET";
    case TokenLibrary::TokenType::CLOSEDBRACKET: return "CLOSEDBRACKET";
    case TokenLibrary::TokenType::NUMBER:        return "NUMBER";
    }
    return "UNKNOWN";
}

/**
 * @brief Parses a multi-line string of "tokenvalue , tokentype" lines into IndexedTokens.
 */
inline TokenReadResult readTokensFromString(const std::string& content) {
    TokenReadResult result;
    std::istringstream stream(content);
    std::string line;
    int lineNum = 0;

    while (std::getline(stream, line)) {
        ++lineNum;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        std::string trimmedLine = TokenReaderDetail::trim(line);
        if (trimmedLine.empty()) {
            continue;
        }

        size_t commaPos = trimmedLine.rfind(',');
        if (commaPos == std::string::npos) {
            result.errorLine = lineNum;
            result.errorMessage = "Malformed token line at line " + std::to_string(lineNum) +
                                  ": expected 'tokenvalue , tokentype' but missing comma.";
            return result;
        }

        std::string valueStr = TokenReaderDetail::trim(trimmedLine.substr(0, commaPos));
        std::string typeStr = TokenReaderDetail::trim(trimmedLine.substr(commaPos + 1));

        if (valueStr.empty()) {
            result.errorLine = lineNum;
            result.errorMessage = "Empty token value at line " + std::to_string(lineNum) + ".";
            return result;
        }

        if (typeStr.empty()) {
            result.errorLine = lineNum;
            result.errorMessage = "Empty token type at line " + std::to_string(lineNum) + ".";
            return result;
        }

        TokenLibrary::TokenType parsedType;
        if (!stringToTokenType(typeStr, parsedType)) {
            result.errorLine = lineNum;
            result.errorMessage = "Unknown or invalid token type '" + typeStr +
                                  "' at line " + std::to_string(lineNum) +
                                  " (token types must be exact uppercase TINY names).";
            return result;
        }

        result.tokens.push_back(IndexedToken{Tokens(valueStr, parsedType), lineNum});
    }

    if (result.tokens.empty()) {
        result.errorLine = -1;
        result.errorMessage = "Input token list is empty.";
        return result;
    }

    result.ok = true;
    return result;
}

/**
 * @brief Loads and parses a "(tokenvalue, tokentype)" list from a text file.
 */
inline TokenReadResult readTokensFromFile(const std::string& filePath) {
    TokenReadResult result;
    if (TokenReaderDetail::trim(filePath).empty()) {
        result.errorMessage = "No input file path provided.";
        return result;
    }

    std::ifstream infile(filePath);
    if (!infile.is_open()) {
        result.errorMessage = "Failed to open input file: '" + filePath + "'.";
        return result;
    }

    std::ostringstream buffer;
    buffer << infile.rdbuf();
    return readTokensFromString(buffer.str());
}

#endif
