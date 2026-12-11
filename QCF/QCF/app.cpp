#include <QFileInfo>
#include <QtWidgets/QApplication>
#include "qcfMainWindow.h"
#include "qcfIoCheck.h"
#include "qcfVersion.h"
#include <QIcon>
#include <QAbstractSpinBox>
#include <QKeyEvent>
#include <QLocale>

namespace
{
    // Numbers are written with a decimal point everywhere (C locale). A
    // comma typed into a number box is taken as the point, so either key
    // works on a Turkish keyboard.
    class qcfDecimalCommaFilter : public QObject
    {
    public:
        using QObject::QObject;

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override
        {
            if (event->type() == QEvent::KeyPress)
            {
                auto* key = static_cast<QKeyEvent*>(event);
                QWidget* widget = qobject_cast<QWidget*>(watched);
                const bool inSpinBox = widget && (qobject_cast<QAbstractSpinBox*>(widget) ||
                    qobject_cast<QAbstractSpinBox*>(widget->parentWidget()));
                if (inSpinBox && key->text() == ",")
                {
                    QKeyEvent point(QEvent::KeyPress, Qt::Key_Period, key->modifiers(), ".");
                    QCoreApplication::sendEvent(watched, &point);
                    return true;
                }
            }
            return QObject::eventFilter(watched, event);
        }
    };
}
int main(int argc, char *argv[])
{
    // Decimal point, not the system's decimal comma, in every number box.
    QLocale::setDefault(QLocale::c());
    QApplication app(argc, argv);
    QApplication::setApplicationName("QCF");
    QApplication::setApplicationVersion(QCF_VERSION_STRING);
    app.installEventFilter(new qcfDecimalCommaFilter(&app));
    // Self check of the project file IO, no window.
    const QStringList arguments = app.arguments();
    const int check = arguments.indexOf("--check-io");
    if (check >= 0 && check + 1 < arguments.size())
        return qcfIoCheck::Run(arguments[check + 1]) ? 0 : 1;
    // Every window (main window, dialogs, message boxes) takes this icon.
    app.setWindowIcon(QIcon(":/QCF/icons/qcf.ico"));
    qcfMainWindow window;
    window.show();
    // The rest of start-up with its progress in the status bar.
    window.Initialize();
    // A project file given on the command line (double click on a .qcf).
    for (int i = 1; i < arguments.size(); ++i)
        if (arguments[i].endsWith(".qcf", Qt::CaseInsensitive) && QFileInfo::exists(arguments[i]))
            window.OpenProjectFile(arguments[i]);
    return app.exec();
}
