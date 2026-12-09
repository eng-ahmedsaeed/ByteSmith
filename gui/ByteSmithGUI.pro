QT += core gui widgets

TARGET = ByteSmithGUI
TEMPLATE = app
CONFIG += c++17

# The parser/scanner headers (ParserEngine.h, SyntaxTree.h, Parser.h, ...)
# live one directory up, at the repository root.
INCLUDEPATH += $$PWD/..

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    SyntaxTreeView.cpp

HEADERS += \
    MainWindow.h \
    SyntaxTreeView.h \
    TreeLayout.h
