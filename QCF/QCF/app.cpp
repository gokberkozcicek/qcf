#include <QtWidgets/QApplication>
#include "qcfMainWindow.h"
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    qcfMainWindow window;
    window.show();
    return app.exec();
}
