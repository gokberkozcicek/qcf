// qcfViewer.cpp
#include "qcfViewer.h"

#include "qcfViewManager.h"

#include <QVBoxLayout>
#include <QMouseEvent>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkSmartPointer.h>

qcfViewer::qcfViewer(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    layout->addWidget(m_vtkWidget);

    auto renderWindow =
        vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();

    m_vtkWidget->setRenderWindow(renderWindow);

    m_viewManager =
        std::make_shared<qcfViewManager>(renderWindow);

    // Watch clicks without taking them from VTK (rotate, pan, zoom).
    m_vtkWidget->installEventFilter(this);
}

bool qcfViewer::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_vtkWidget)
    {
        if (event->type() == QEvent::MouseButtonPress)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            if (mouse->button() == Qt::LeftButton)
                m_pressPosition = mouse->position().toPoint();
        }
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            const QPoint position = mouse->position().toPoint();
            // A drag rotates the view: only a click clears the selection.
            if (mouse->button() == Qt::LeftButton &&
                (position - m_pressPosition).manhattanLength() <= 3)
            {
                // VTK counts device pixels from the bottom left.
                const double ratio = m_vtkWidget->devicePixelRatioF();
                const int x = static_cast<int>(position.x() * ratio);
                const int y = static_cast<int>((m_vtkWidget->height() - position.y()) * ratio);
                if (!m_viewManager->HasGeometryAt(x, y))
                    emit emptySpaceClicked();
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

qcfViewer::~qcfViewer() = default;
