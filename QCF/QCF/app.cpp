#include <QtWidgets/QApplication>
#include "qcfMainWindow.h"
#include <QIcon>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Every window (main window, dialogs, message boxes) takes this icon.
    app.setWindowIcon(QIcon(":/QCF/icons/qcf.ico"));
    qcfMainWindow window;
    window.show();
    return app.exec();
}
