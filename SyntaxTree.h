#ifndef SYNTAX_TREE_H
#define SYNTAX_TREE_H

#include <memory>
#include <sstream>
#include <string>
#include <vector>

/**
 * @brief High-level category of a TINY syntax tree node.
 */
enum class NodeCategory {
    STATEMENT,
    EXPRESSION
};

/**
 * @brief Specific TINY syntax tree node kinds (5 statement kinds, 3 expression kinds).
 */
enum class NodeKind {
    IF,
    REPEAT,
    ASSIGN,
    READ,
    WRITE,
    OP,
    CONST,
    ID
};

/**
 * @brief Represents a node in the TINY language Abstract Syntax Tree.
 */
struct TreeNode {
    NodeCategory category;
    NodeKind kind;
    std::string value;
    std::vector<std::unique_ptr<TreeNode>> children;
    std::unique_ptr<TreeNode> sibling;

    TreeNode(NodeCategory cat, NodeKind k, std::string val = "")
        : category(cat), kind(k), value(std::move(val)) {}

    /**
     * @brief Returns the GUI shape for this node ("rect" for statements, "oval" for expressions).
     */
    std::string shape() const {
        return category == NodeCategory::STATEMENT ? "rect" : "oval";
    }

    /**
     * @brief Returns the lowercase string name of the node kind.
     */
    std::string kindString() const {
        switch (kind) {
        case NodeKind::IF:     return "if";
        case NodeKind::REPEAT: return "repeat";
        case NodeKind::ASSIGN: return "assign";
        case NodeKind::READ:   return "read";
        case NodeKind::WRITE:  return "write";
        case NodeKind::OP:     return "op";
        case NodeKind::CONST:  return "const";
        case NodeKind::ID:     return "id";
        }
        return "unknown";
    }

    /**
     * @brief Returns the display label matching the textbook TINY syntax tree convention.
     */
    std::string displayLabel() const {
        if (value.empty()) {
            return kindString();
        }
        return kindString() + " (" + value + ")";
    }

    static std::unique_ptr<TreeNode> makeStmt(NodeKind k, const std::string& val = "") {
        return std::make_unique<TreeNode>(NodeCategory::STATEMENT, k, val);
    }

    static std::unique_ptr<TreeNode> makeExp(NodeKind k, const std::string& val = "") {
        return std::make_unique<TreeNode>(NodeCategory::EXPRESSION, k, val);
    }
};

/**
 * @brief Result returned by the TINY parser, including status, error details, and syntax tree root.
 */
struct ParseResult {
    bool accepted = false;
    std::string errorMessage;
    int errorLine = -1;
    std::unique_ptr<TreeNode> root;
};

namespace SyntaxTreeDetail {

inline void writeIndent(std::ostringstream& oss, int indentLevel) {
    for (int i = 0; i < indentLevel; ++i) {
        oss << "  ";
    }
}

inline void serializeNodeText(const TreeNode* node, std::ostringstream& oss, int indentLevel) {
    const TreeNode* current = node;
    while (current) {
        writeIndent(oss, indentLevel);
        if (current->category == NodeCategory::STATEMENT) {
            oss << "[" << current->displayLabel() << "]\n";
        } else {
            oss << "(" << current->displayLabel() << ")\n";
        }

        for (const auto& child : current->children) {
            if (child) {
                serializeNodeText(child.get(), oss, indentLevel + 1);
            }
        }

        current = current->sibling.get();
    }
}

} // namespace SyntaxTreeDetail

/**
 * @brief Serializes a ParseResult into a human-readable indented text syntax tree.
 */
inline std::string serializeToTextTree(const ParseResult& result) {
    std::ostringstream oss;
    oss << "Status: " << (result.accepted ? "ACCEPTED" : "REJECTED") << "\n";
    if (!result.accepted) {
        if (result.errorLine > 0) {
            oss << "Line: " << result.errorLine << "\n";
        }
        oss << "Error: " << result.errorMessage << "\n";
        return oss.str();
    }

    oss << "Syntax Tree:\n";
    if (result.root) {
        SyntaxTreeDetail::serializeNodeText(result.root.get(), oss, 1);
    }
    return oss.str();
}

#endif
