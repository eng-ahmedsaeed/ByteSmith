#include "MainWindow.h"

#include <utility>

#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSplitter>
#include <QTextStream>
#include <QVBoxLayout>
#include <QWidget>

#include "SyntaxTreeView.h"

namespace {

const char* kIdleStyle = "padding: 6px; font-weight: bold;";
const char* kAcceptedStyle =
    "padding: 6px; font-weight: bold; color: #1a7f37; background-color: #e9f9ee; border: 1px solid #b7ebc6;";
const char* kRejectedStyle =
    "padding: 6px; font-weight: bold; color: #b42318; background-color: #fdecea; border: 1px solid #f5c2c7;";

QString readWholeFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return QString();
    }
    QTextStream in(&file);
    return in.readAll();
}

} // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("ByteSmith - TINY Parser & Syntax Tree Viewer");
    resize(1200, 760);

    auto* central = new QWidget(this);
    auto* outerLayout = new QHBoxLayout(central);

    auto* splitter = new QSplitter(Qt::Horizontal, central);

    // ---- Left panel: input + controls ----
    auto* leftPanel = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(leftPanel);

    auto* inputLabel =
        new QLabel("Token list, one \"tokenvalue , tokentype\" pair per line:", leftPanel);

    tokenEdit_ = new QPlainTextEdit(leftPanel);
    tokenEdit_->setPlaceholderText(
        "read , READ\n"
        "x , IDENTIFIER\n"
        "; , SEMICOLON\n"
        "write , WRITE\n"
        "x , IDENTIFIER\n"
        "end , END");
    QFont mono;
    mono.setStyleHint(QFont::Monospace);
    mono.setFamily("Courier New");
    tokenEdit_->setFont(mono);

    auto* parseButton = new QPushButton("Parse && Draw Tree", leftPanel);
    auto* loadTokenButton = new QPushButton("Load Token File...", leftPanel);
    auto* loadSourceButton = new QPushButton("Load TINY Source File (Scan + Parse)...", leftPanel);
    auto* clearButton = new QPushButton("Clear", leftPanel);

    statusLabel_ = new QLabel("No program parsed yet.", leftPanel);
    statusLabel_->setWordWrap(true);
    statusLabel_->setStyleSheet(kIdleStyle);

    leftLayout->addWidget(inputLabel);
    leftLayout->addWidget(tokenEdit_, 1);
    leftLayout->addWidget(parseButton);
    leftLayout->addWidget(loadTokenButton);
    leftLayout->addWidget(loadSourceButton);
    leftLayout->addWidget(clearButton);
    leftLayout->addWidget(statusLabel_);

    // ---- Right panel: tree canvas + export ----
    auto* rightPanel = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(rightPanel);

    auto* treeLabel = new QLabel(
        "Syntax tree -- rectangles = statements, ovals = expressions; "
        "solid lines = children, dashed lines = next statement. "
        "Scroll to zoom, drag to pan.",
        rightPanel);
    treeLabel->setWordWrap(true);

    treeView_ = new SyntaxTreeView(rightPanel);

    auto* exportLayout = new QHBoxLayout();
    saveImageButton_ = new QPushButton("Save Tree as Image...", rightPanel);
    saveTextButton_ = new QPushButton("Save Text Tree...", rightPanel);
    saveImageButton_->setEnabled(false);
    saveTextButton_->setEnabled(false);
    exportLayout->addWidget(saveImageButton_);
    exportLayout->addWidget(saveTextButton_);

    rightLayout->addWidget(treeLabel);
    rightLayout->addWidget(treeView_, 1);
    rightLayout->addLayout(exportLayout);

    splitter->addWidget(leftPanel);
    splitter->addWidget(rightPanel);
    splitter->setStretchFactor(0, 0);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>{420, 780});

    outerLayout->addWidget(splitter);
    setCentralWidget(central);

    connect(parseButton, &QPushButton::clicked, this, &MainWindow::onParseClicked);
    connect(loadTokenButton, &QPushButton::clicked, this, &MainWindow::onLoadTokenFile);
    connect(loadSourceButton, &QPushButton::clicked, this, &MainWindow::onLoadSourceFile);
    connect(clearButton, &QPushButton::clicked, this, &MainWindow::onClear);
    connect(saveImageButton_, &QPushButton::clicked, this, &MainWindow::onSaveImage);
    connect(saveTextButton_, &QPushButton::clicked, this, &MainWindow::onSaveTextTree);
}

void MainWindow::onParseClicked() {
    applyResult(parseTokenText(tokenEdit_->toPlainText().toStdString()));
}

void MainWindow::onLoadTokenFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Open Token List File", QString(), "Text Files (*.txt);;All Files (*)");
    if (path.isEmpty()) {
        return; // User pressed Cancel: not an error, do nothing.
    }

    const QString content = readWholeFile(path);
    if (!content.isEmpty()) {
        tokenEdit_->setPlainText(content);
    }

    // Reuse the existing, already-tested file-reading/parsing pipeline
    // directly, rather than re-parsing the text we just loaded above.
    applyResult(parseTokenFile(path.toStdString()));
}

void MainWindow::onLoadSourceFile() {
    const QString path = QFileDialog::getOpenFileName(
        this, "Open TINY Source File", QString(),
        "TINY Source Files (*.tny *.tiny *.txt);;All Files (*)");
    if (path.isEmpty()) {
        return; // User pressed Cancel.
    }

    const QString content = readWholeFile(path);
    if (!content.isEmpty()) {
        tokenEdit_->setPlainText(content);
    }

    applyResult(parseTinySourceFile(path.toStdString()));
}

void MainWindow::onClear() {
    tokenEdit_->clear();
    applyResult(ParseResult());
    statusLabel_->setText("No program parsed yet.");
    statusLabel_->setStyleSheet(kIdleStyle);
}

void MainWindow::onSaveImage() {
    if (!lastResult_.accepted || !lastResult_.root) {
        QMessageBox::information(this, "Nothing to Save", "Parse an accepted program first.");
        return;
    }
    const QString path = QFileDialog::getSaveFileName(
        this, "Save Tree as Image", "syntax_tree.png", "PNG Image (*.png);;JPEG Image (*.jpg)");
    if (path.isEmpty()) {
        return;
    }
    if (!treeView_->saveAsImage(path)) {
        QMessageBox::warning(this, "Save Failed", "Could not save the image to:\n" + path);
    }
}

void MainWindow::onSaveTextTree() {
    const QString path =
        QFileDialog::getSaveFileName(this, "Save Text Tree", "syntax_tree.txt", "Text Files (*.txt)");
    if (path.isEmpty()) {
        return;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Save Failed", "Could not open file for writing:\n" + path);
        return;
    }
    QTextStream out(&file);
    out << QString::fromStdString(serializeToTextTree(lastResult_));
}

void MainWindow::applyResult(ParseResult&& result) {
    lastResult_ = std::move(result);
    treeView_->setTree(lastResult_.accepted ? lastResult_.root.get() : nullptr);

    saveImageButton_->setEnabled(lastResult_.accepted && lastResult_.root != nullptr);
    saveTextButton_->setEnabled(!lastResult_.errorMessage.empty() || lastResult_.accepted);

    if (lastResult_.accepted) {
        statusLabel_->setText("ACCEPTED -- the token list is a valid TINY program.");
        statusLabel_->setStyleSheet(kAcceptedStyle);
    } else if (!lastResult_.errorMessage.empty()) {
        QString message = "REJECTED";
        if (lastResult_.errorLine > 0) {
            message += QString(" (line %1)").arg(lastResult_.errorLine);
        }
        message += ": " + QString::fromStdString(lastResult_.errorMessage);
        statusLabel_->setText(message);
        statusLabel_->setStyleSheet(kRejectedStyle);
    } else {
        statusLabel_->setText("No program parsed yet.");
        statusLabel_->setStyleSheet(kIdleStyle);
    }
}
