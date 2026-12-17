#include "MainWindow.h"
#include "PathUtil.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(QString::fromStdString(gameDataFile("images/menu_icon.png"))));
    MainWindow window;
    window.show();
    return app.exec();
}
