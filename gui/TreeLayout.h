#ifndef TREE_LAYOUT_H
#define TREE_LAYOUT_H

#include <algorithm>
#include <vector>

#include "SyntaxTree.h"

/**
 * @brief One TreeNode placed at a 2D position (node centers, in layout units).
 */
struct PositionedNode {
    const TreeNode* node = nullptr;
    double x = 0.0;
    double y = 0.0;
};

/**
 * @brief A connector to draw between two already-positioned nodes.
 *
 * isSibling == false -> "child" edge: drawn vertically/downward from a
 *   statement/expression to one of its real children (TreeNode::children).
 * isSibling == true  -> "sibling" edge: drawn horizontally/rightward between
 *   consecutive statements of the same stmt-sequence (TreeNode::sibling).
 */
struct LayoutEdge {
    const TreeNode* from = nullptr;
    const TreeNode* to = nullptr;
    bool isSibling = false;
};

/**
 * @brief Computes a non-overlapping 2D layout for a TINY syntax tree.
 *
 * The TINY AST (see SyntaxTree.h) is not a plain tree: a node's `children`
 * are its real operands/branches (drawn one level down), while `sibling`
 * threads together the statements of a stmt-sequence (drawn at the *same*
 * depth, side by side) -- e.g. an if-statement's then-part is itself a
 * chain of sibling statements, not a single child.
 *
 * layoutChain() treats a node and its sibling-chain as a horizontal row at
 * a given depth; each node in that row reserves exactly enough horizontal
 * space for the subtrees of its own children (which may themselves be
 * chains), so no two subtrees ever overlap.
 */
class TreeLayoutEngine {
public:
    struct Options {
        double nodeWidth = 90.0;   // minimum horizontal space reserved per node
        double nodeHeight = 44.0;  // drawn node height (used by caller for shapes)
        double hSpacing = 26.0;    // horizontal gap between adjacent subtrees
        double vSpacing = 95.0;    // vertical distance between depth levels
    };

    struct Result {
        std::vector<PositionedNode> positions;
        std::vector<LayoutEdge> edges;
        double totalWidth = 0.0;
        double totalHeight = 0.0;
    };

    TreeLayoutEngine() : opts_() {}
    explicit TreeLayoutEngine(const Options& opts) : opts_(opts) {}

    const Options& options() const { return opts_; }

    Result layout(const TreeNode* root) {
        Result res;
        if (!root) {
            return res;
        }
        int maxDepth = 0;
        double width = layoutChain(root, 0, 0.0, res, maxDepth);
        res.totalWidth = width;
        res.totalHeight = static_cast<double>(maxDepth + 1) * opts_.vSpacing;
        return res;
    }

private:
    Options opts_;

    // Lays out the horizontal row formed by `first` and its sibling chain at
    // vertical level `depth`, starting at horizontal offset `xStart`.
    // Returns the total horizontal width consumed by the whole row.
    double layoutChain(const TreeNode* first, int depth, double xStart,
                        Result& res, int& maxDepth) {
        maxDepth = std::max(maxDepth, depth);

        double x = xStart;
        const TreeNode* prev = nullptr;
        const TreeNode* cur = first;

        while (cur) {
            // Lay out each real child's subtree (a child may itself head its
            // own sibling chain, e.g. an if-statement's then/else parts).
            std::vector<double> childCenters;
            childCenters.reserve(cur->children.size());
            double childX = x;
            double childrenWidth = 0.0;

            for (size_t i = 0; i < cur->children.size(); ++i) {
                const TreeNode* child = cur->children[i].get();
                if (!child) {
                    continue;
                }
                double before = childX;
                double consumed = layoutChain(child, depth + 1, childX, res, maxDepth);
                childCenters.push_back(before + consumed / 2.0);
                childX += consumed + opts_.hSpacing;
                childrenWidth += consumed;
                res.edges.push_back(LayoutEdge{cur, child, false});
            }
            if (!childCenters.empty()) {
                childrenWidth += static_cast<double>(childCenters.size() - 1) * opts_.hSpacing;
            }

            double ownWidth = std::max(opts_.nodeWidth, childrenWidth);
            double centerX = childCenters.empty()
                                  ? (x + ownWidth / 2.0)
                                  : (childCenters.front() + childCenters.back()) / 2.0;

            res.positions.push_back(PositionedNode{cur, centerX, static_cast<double>(depth) * opts_.vSpacing});

            if (prev) {
                res.edges.push_back(LayoutEdge{prev, cur, true});
            }

            x += ownWidth + opts_.hSpacing;
            prev = cur;
            cur = cur->sibling.get();
        }

        double total = x - xStart;
        if (total > 0.0) {
            total -= opts_.hSpacing; // drop the trailing gap after the last node
        }
        return std::max(total, opts_.nodeWidth);
    }
};

#endif
