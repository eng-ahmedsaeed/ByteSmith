#include "SyntaxTreeView.h"

#include <QBrush>
#include <QFont>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QImage>
#include <QMap>
#include <QPainter>
#include <QPen>
#include <QWheelEvent>

#include "TreeLayout.h"

namespace {
const QColor kStatementFill(207, 226, 243);
const QColor kExpressionFill(255, 236, 196);
const QColor kChildEdge(40, 40, 40);
const QColor kSiblingEdge(130, 130, 130);
} // namespace

SyntaxTreeView::SyntaxTreeView(QWidget* parent) : QGraphicsView(parent) {
    scene_ = new QGraphicsScene(this);
    setScene(scene_);
    setRenderHint(QPainter::Antialiasing, true);
    setRenderHint(QPainter::TextAntialiasing, true);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setBackgroundBrush(QBrush(QColor(250, 250, 250)));
    scene_->setSceneRect(0, 0, 400, 200);
}

void SyntaxTreeView::setTree(const TreeNode* root) {
    scene_->clear();
    resetTransform();
    hasTree_ = (root != nullptr);

    if (!root) {
        scene_->setSceneRect(0, 0, 400, 200);
        return;
    }

    TreeLayoutEngine engine;
    TreeLayoutEngine::Result layout = engine.layout(root);
    const TreeLayoutEngine::Options& opts = engine.options();

    QMap<const TreeNode*, QPointF> centers;
    for (const PositionedNode& p : layout.positions) {
        centers.insert(p.node, QPointF(p.x, p.y));
    }

    const double halfW = opts.nodeWidth / 2.0 - 6.0;
    const double halfH = opts.nodeHeight / 2.0;

    // Draw edges first so node shapes sit on top of the connecting lines.
    for (const LayoutEdge& e : layout.edges) {
        if (!centers.contains(e.from) || !centers.contains(e.to)) {
            continue;
        }
        const QPointF a = centers.value(e.from);
        const QPointF b = centers.value(e.to);

        QPen pen(e.isSibling ? kSiblingEdge : kChildEdge);
        pen.setWidthF(e.isSibling ? 1.2 : 1.8);
        if (e.isSibling) {
            pen.setStyle(Qt::DashLine);
        }

        QPointF p1;
        QPointF p2;
        if (e.isSibling) {
            p1 = QPointF(a.x() + halfW, a.y());
            p2 = QPointF(b.x() - halfW, b.y());
        } else {
            p1 = QPointF(a.x(), a.y() + halfH);
            p2 = QPointF(b.x(), b.y() - halfH);
        }
        auto* line = scene_->addLine(QLineF(p1, p2), pen);
        line->setZValue(0);
    }

    // Draw node shapes + labels on top.
    QFont font;
    font.setPointSize(9);
    for (const PositionedNode& p : layout.positions) {
        const QRectF rect(p.x - halfW, p.y - halfH, halfW * 2.0, halfH * 2.0);
        const QString label = QString::fromStdString(p.node->displayLabel());

        if (p.node->category == NodeCategory::STATEMENT) {
            auto* item = scene_->addRect(rect, QPen(Qt::black), QBrush(kStatementFill));
            item->setZValue(1);
        } else {
            auto* item = scene_->addEllipse(rect, QPen(Qt::black), QBrush(kExpressionFill));
            item->setZValue(1);
        }

        auto* text = scene_->addSimpleText(label, font);
        text->setZValue(2);
        const QRectF textRect = text->boundingRect();
        text->setPos(p.x - textRect.width() / 2.0, p.y - textRect.height() / 2.0);
    }

    const QRectF bounds(-50, -50, layout.totalWidth + 100, layout.totalHeight + 100);
    scene_->setSceneRect(bounds);
    fitInView(bounds, Qt::KeepAspectRatio);
}

bool SyntaxTreeView::saveAsImage(const QString& filePath) const {
    if (scene_->items().isEmpty()) {
        return false;
    }
    const QRectF rect = scene_->itemsBoundingRect().adjusted(-20, -20, 20, 20);
    QImage image(rect.size().toSize(), QImage::Format_ARGB32);
    image.fill(Qt::white);

    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing, true);
    scene_->render(&painter, QRectF(QPointF(0, 0), rect.size()), rect);
    painter.end();

    return image.save(filePath);
}

void SyntaxTreeView::wheelEvent(QWheelEvent* event) {
    constexpr double kZoomFactor = 1.15;
    if (event->angleDelta().y() > 0) {
        scale(kZoomFactor, kZoomFactor);
    } else {
        scale(1.0 / kZoomFactor, 1.0 / kZoomFactor);
    }
    event->accept();
}
