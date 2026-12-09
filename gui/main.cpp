#include <QApplication>

#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("ByteSmith Parser GUI");
    QApplication::setOrganizationName("ByteSmith");

    MainWindow window;
    window.show();

    return QApplication::exec();
}
