#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>

#include "ParserEngine.h"

class QPlainTextEdit;
class QLabel;
class QPushButton;
class SyntaxTreeView;

/**
 * @brief Main window: token/source input on the left, syntax tree canvas on
 * the right. Uses only the existing parseTokenText()/parseTokenFile()/
 * parseTinySourceFile() entry points from ParserEngine.h -- no parsing logic
 * is duplicated here.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onParseClicked();
    void onLoadTokenFile();
    void onLoadSourceFile();
    void onSaveImage();
    void onSaveTextTree();
    void onClear();

private:
    void applyResult(ParseResult&& result);

    QPlainTextEdit* tokenEdit_ = nullptr;
    SyntaxTreeView* treeView_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QPushButton* saveImageButton_ = nullptr;
    QPushButton* saveTextButton_ = nullptr;

    ParseResult lastResult_;
};

#endif
