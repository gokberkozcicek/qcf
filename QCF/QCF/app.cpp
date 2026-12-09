#include <QtWidgets/QApplication>
#include "qcfMainWindow.h"
#include "qcfIoCheck.h"
#include <QIcon>
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    // Self check of the project file IO, no window.
    const QStringList arguments = app.arguments();
    const int check = arguments.indexOf("--check-io");
    if (check >= 0 && check + 1 < arguments.size())
        return qcfIoCheck::Run(arguments[check + 1]) ? 0 : 1;
    // Every window (main window, dialogs, message boxes) takes this icon.
    app.setWindowIcon(QIcon(":/QCF/icons/qcf.ico"));
    qcfMainWindow window;
    window.show();
    return app.exec();
}
