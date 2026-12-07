#ifndef PARSER_H
#define PARSER_H

#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include "SyntaxTree.h"
#include "TokenReader.h"

/**
 * @brief Recursive-descent parser for the TINY language based on its EBNF grammar.
 */
class Parser {
public:
    explicit Parser(const std::vector<IndexedToken>& inputTokens)
        : tokens_(inputTokens), pos_(0) {}

    explicit Parser(const std::vector<Tokens>& rawTokens) : pos_(0) {
        tokens_.reserve(rawTokens.size());
        for (size_t i = 0; i < rawTokens.size(); ++i) {
            tokens_.push_back(IndexedToken{rawTokens[i], static_cast<int>(i + 1)});
        }
    }

    /**
     * @brief Parses the token stream and returns a ParseResult with acceptance status and AST.
     */
    ParseResult parse() {
        pos_ = 0;
        ParseResult result;

        if (tokens_.empty()) {
            result.accepted = false;
            result.errorMessage = "Input token list is empty.";
            result.errorLine = -1;
            return result;
        }

        try {
            result.root = parseProgram();
            result.accepted = true;
        } catch (const ParseError& err) {
            result.accepted = false;
            result.errorMessage = err.what();
            result.errorLine = err.line();
            result.root.reset();
        }
        return result;
    }

private:
    class ParseError : public std::runtime_error {
    public:
        ParseError(const std::string& msg, int line)
            : std::runtime_error(msg), line_(line) {}

        int line() const { return line_; }

    private:
        int line_;
    };

    std::vector<IndexedToken> tokens_;
    size_t pos_;

    bool isAtEnd() const {
        return pos_ >= tokens_.size();
    }

    const IndexedToken& peek() const {
        return tokens_[pos_];
    }

    bool check(TokenLibrary::TokenType type) const {
        return !isAtEnd() && peek().token.tokenType == type;
    }

    [[noreturn]] void throwUnexpected(const std::string& expectedDesc) const {
        if (isAtEnd()) {
            int lastLine = tokens_.empty() ? -1 : tokens_.back().lineNumber;
            throw ParseError("Syntax error: expected " + expectedDesc + ", but reached end of input.", lastLine);
        }
        const IndexedToken& cur = peek();
        throw ParseError(
            "Syntax error at line " + std::to_string(cur.lineNumber) +
            ": expected " + expectedDesc + ", found " +
            tokenTypeToName(cur.token.tokenType) + " ('" + cur.token.tokenValue + "').",
            cur.lineNumber
        );
    }

    IndexedToken match(TokenLibrary::TokenType expected) {
        if (check(expected)) {
            return tokens_[pos_++];
        }
        throwUnexpected(tokenTypeToName(expected));
    }

    // program -> stmt-sequence
    std::unique_ptr<TreeNode> parseProgram() {
        auto root = parseStmtSequence();
        if (!isAtEnd()) {
            const IndexedToken& extra = peek();
            throw ParseError(
                "Syntax error at line " + std::to_string(extra.lineNumber) +
                ": unexpected trailing token " + tokenTypeToName(extra.token.tokenType) +
                " ('" + extra.token.tokenValue + "') after end of program.",
                extra.lineNumber
            );
        }
        return root;
    }

    // stmt-sequence -> statement { ; statement }
    std::unique_ptr<TreeNode> parseStmtSequence() {
        auto first = parseStatement();
        TreeNode* tail = first.get();

        while (check(TokenLibrary::TokenType::SEMICOLON)) {
            match(TokenLibrary::TokenType::SEMICOLON);
            auto next = parseStatement();
            tail->sibling = std::move(next);
            tail = tail->sibling.get();
        }
        return first;
    }

    // statement -> if-stmt | repeat-stmt | assign-stmt | read-stmt | write-stmt
    std::unique_ptr<TreeNode> parseStatement() {
        if (isAtEnd()) {
            throwUnexpected("a statement (IF, REPEAT, IDENTIFIER, READ, or WRITE)");
        }

        switch (peek().token.tokenType) {
        case TokenLibrary::TokenType::IF:         return parseIfStmt();
        case TokenLibrary::TokenType::REPEAT:     return parseRepeatStmt();
        case TokenLibrary::TokenType::IDENTIFIER: return parseAssignStmt();
        case TokenLibrary::TokenType::READ:       return parseReadStmt();
        case TokenLibrary::TokenType::WRITE:      return parseWriteStmt();
        default:
            throwUnexpected("a statement (IF, REPEAT, IDENTIFIER, READ, or WRITE)");
        }
    }

    // if-stmt -> if exp then stmt-sequence [ else stmt-sequence ] end
    std::unique_ptr<TreeNode> parseIfStmt() {
        match(TokenLibrary::TokenType::IF);
        auto node = TreeNode::makeStmt(NodeKind::IF);

        node->children.push_back(parseExp());
        match(TokenLibrary::TokenType::THEN);
        node->children.push_back(parseStmtSequence());

        if (check(TokenLibrary::TokenType::ELSE)) {
            match(TokenLibrary::TokenType::ELSE);
            node->children.push_back(parseStmtSequence());
        }

        match(TokenLibrary::TokenType::END);
        return node;
    }

    // repeat-stmt -> repeat stmt-sequence until exp
    std::unique_ptr<TreeNode> parseRepeatStmt() {
        match(TokenLibrary::TokenType::REPEAT);
        auto node = TreeNode::makeStmt(NodeKind::REPEAT);

        node->children.push_back(parseStmtSequence());
        match(TokenLibrary::TokenType::UNTIL);
        node->children.push_back(parseExp());

        return node;
    }

    // assign-stmt -> identifier := exp
    std::unique_ptr<TreeNode> parseAssignStmt() {
        IndexedToken idTok = match(TokenLibrary::TokenType::IDENTIFIER);
        auto node = TreeNode::makeStmt(NodeKind::ASSIGN, idTok.token.tokenValue);

        match(TokenLibrary::TokenType::ASSIGN);
        node->children.push_back(parseExp());

        return node;
    }

    // read-stmt -> read identifier
    std::unique_ptr<TreeNode> parseReadStmt() {
        match(TokenLibrary::TokenType::READ);
        IndexedToken idTok = match(TokenLibrary::TokenType::IDENTIFIER);
        return TreeNode::makeStmt(NodeKind::READ, idTok.token.tokenValue);
    }

    // write-stmt -> write exp
    std::unique_ptr<TreeNode> parseWriteStmt() {
        match(TokenLibrary::TokenType::WRITE);
        auto node = TreeNode::makeStmt(NodeKind::WRITE);
        node->children.push_back(parseExp());
        return node;
    }

    // exp -> simple-exp [ comparison-op simple-exp ]
    std::unique_ptr<TreeNode> parseExp() {
        auto left = parseSimpleExp();

        if (check(TokenLibrary::TokenType::LESSTHAN) || check(TokenLibrary::TokenType::EQUAL)) {
            IndexedToken opTok = tokens_[pos_++];
            auto opNode = TreeNode::makeExp(NodeKind::OP, opTok.token.tokenValue);
            opNode->children.push_back(std::move(left));
            opNode->children.push_back(parseSimpleExp());
            return opNode;
        }

        return left;
    }

    // simple-exp -> term { addop term }
    std::unique_ptr<TreeNode> parseSimpleExp() {
        auto left = parseTerm();

        while (check(TokenLibrary::TokenType::PLUS) || check(TokenLibrary::TokenType::MINUS)) {
            IndexedToken opTok = tokens_[pos_++];
            auto opNode = TreeNode::makeExp(NodeKind::OP, opTok.token.tokenValue);
            opNode->children.push_back(std::move(left));
            opNode->children.push_back(parseTerm());
            left = std::move(opNode);
        }

        return left;
    }

    // term -> factor { mulop factor }
    std::unique_ptr<TreeNode> parseTerm() {
        auto left = parseFactor();

        while (check(TokenLibrary::TokenType::MULT) || check(TokenLibrary::TokenType::DIV)) {
            IndexedToken opTok = tokens_[pos_++];
            auto opNode = TreeNode::makeExp(NodeKind::OP, opTok.token.tokenValue);
            opNode->children.push_back(std::move(left));
            opNode->children.push_back(parseFactor());
            left = std::move(opNode);
        }

        return left;
    }

    // factor -> ( exp ) | number | identifier
    std::unique_ptr<TreeNode> parseFactor() {
        if (check(TokenLibrary::TokenType::OPENBRACKET)) {
            match(TokenLibrary::TokenType::OPENBRACKET);
            auto inner = parseExp();
            match(TokenLibrary::TokenType::CLOSEDBRACKET);
            return inner;
        }

        if (check(TokenLibrary::TokenType::NUMBER)) {
            IndexedToken numTok = match(TokenLibrary::TokenType::NUMBER);
            return TreeNode::makeExp(NodeKind::CONST, numTok.token.tokenValue);
        }

        if (check(TokenLibrary::TokenType::IDENTIFIER)) {
            IndexedToken idTok = match(TokenLibrary::TokenType::IDENTIFIER);
            return TreeNode::makeExp(NodeKind::ID, idTok.token.tokenValue);
        }

        throwUnexpected("a factor ('(', NUMBER, or IDENTIFIER)");
    }
};

#endif
