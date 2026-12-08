// qcfViewer.cpp
#include "qcfViewer.h"

#include "qcfViewManager.h"

#include <QVBoxLayout>
#include <QMouseEvent>
#include <QMenu>
#include <QTimer>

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
            if (mouse->button() == Qt::RightButton)
                m_rightPressPosition = mouse->position().toPoint();
        }
        else if (event->type() == QEvent::MouseButtonRelease)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            const QPoint position = mouse->position().toPoint();

            // Right click (VTK zooms on a right drag): context menu.
            if (mouse->button() == Qt::RightButton &&
                (position - m_rightPressPosition).manhattanLength() <= 3)
            {
                // After VTK has seen the release too (else it keeps zooming).
                const QPoint global = m_vtkWidget->mapToGlobal(position);
                QTimer::singleShot(0, this, [this, global]()
                {
                    QMenu menu(this);
                    QAction* zoomFit = menu.addAction("Zoom Fit");
                    connect(zoomFit, &QAction::triggered, this, &qcfViewer::ZoomFit);
                    menu.exec(global);
                });
            }
            // A drag rotates the view: only a click clears the selection.
            if (mouse->button() == Qt::LeftButton &&
                (position - m_pressPosition).manhattanLength() <= 3)
            {
                // VTK counts device pixels from the bottom left.
                const double ratio = m_vtkWidget->devicePixelRatioF();
                const int x = static_cast<int>(position.x() * ratio);
                const int y = static_cast<int>((m_vtkWidget->height() - position.y()) * ratio);
                double point[3];
                if (m_viewManager->PickPoint(x, y, point))
                    emit geometryClicked(point[0], point[1], point[2],
                        mouse->modifiers().testFlag(Qt::ControlModifier));
                else
                    emit emptySpaceClicked();
            }
        }
    }
    return QWidget::eventFilter(watched, event);
}

qcfViewer::~qcfViewer() = default;

void qcfViewer::ZoomFit()
{
    m_viewManager->ZoomFit();
}
