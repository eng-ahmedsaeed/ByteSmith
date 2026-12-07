#ifndef PARSER_ENGINE_H
#define PARSER_ENGINE_H

#include <fstream>
#include <string>
#include "Parser.h"
#include "Scanner.h"
#include "SyntaxTree.h"
#include "TokenReader.h"

/**
 * @brief Parses a multi-line string containing "tokenvalue , tokentype" pairs.
 */
inline ParseResult parseTokenText(const std::string& tokenListText) {
    TokenReadResult readRes = readTokensFromString(tokenListText);
    if (!readRes.ok) {
        ParseResult res;
        res.accepted = false;
        res.errorMessage = readRes.errorMessage;
        res.errorLine = readRes.errorLine;
        return res;
    }
    Parser parser(readRes.tokens);
    return parser.parse();
}

/**
 * @brief Loads a "(tokenvalue , tokentype)" text file and parses it into a TINY syntax tree.
 */
inline ParseResult parseTokenFile(const std::string& filePath) {
    TokenReadResult readRes = readTokensFromFile(filePath);
    if (!readRes.ok) {
        ParseResult res;
        res.accepted = false;
        res.errorMessage = readRes.errorMessage;
        res.errorLine = readRes.errorLine;
        return res;
    }
    Parser parser(readRes.tokens);
    return parser.parse();
}

/**
 * @brief Bonus helper: scans a raw TINY source file with Scanner and parses the resulting tokens.
 */
inline ParseResult parseTinySourceFile(const std::string& filePath) {
    if (TokenReaderDetail::trim(filePath).empty()) {
        ParseResult res;
        res.accepted = false;
        res.errorMessage = "No TINY source file path provided.";
        return res;
    }

    std::ifstream infile(filePath);
    if (!infile.is_open()) {
        ParseResult res;
        res.accepted = false;
        res.errorMessage = "Failed to open TINY source file: '" + filePath + "'.";
        return res;
    }

    std::ofstream dummyOut;
    Scanner scanner(infile, dummyOut, false);
    std::vector<Tokens> tokens = scanner.getTokensVector();
    if (tokens.empty()) {
        ParseResult res;
        res.accepted = false;
        res.errorMessage = "Scanned TINY source file produced no tokens.";
        return res;
    }

    Parser parser(tokens);
    return parser.parse();
}

#endif
