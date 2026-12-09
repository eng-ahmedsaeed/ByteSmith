#ifndef SYNTAX_TREE_VIEW_H
#define SYNTAX_TREE_VIEW_H

#include <QGraphicsView>

#include "SyntaxTree.h"

class QGraphicsScene;
class QWheelEvent;

/**
 * @brief Draws a TINY ParseResult's syntax tree on a zoomable/pannable canvas.
 *
 * Statement nodes are drawn as rectangles, expression nodes as ovals.
 * Solid lines connect a node to its real children (TreeNode::children,
 * downward). Dashed lines connect consecutive statements of the same
 * stmt-sequence (TreeNode::sibling, rightward) -- matching the convention
 * documented in the project's README.
 */
class SyntaxTreeView : public QGraphicsView {
    Q_OBJECT

public:
    explicit SyntaxTreeView(QWidget* parent = nullptr);

    /** Rebuilds the drawing from a parsed syntax tree. Pass nullptr to clear. */
    void setTree(const TreeNode* root);

    /** Renders the current scene to an image file (PNG/JPG). */
    bool saveAsImage(const QString& filePath) const;

    /** True if a tree is currently drawn (used to grey out export actions). */
    bool hasTree() const { return hasTree_; }

protected:
    void wheelEvent(QWheelEvent* event) override;

private:
    QGraphicsScene* scene_;
    bool hasTree_ = false;
};

#endif
