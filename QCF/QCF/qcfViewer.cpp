// qcfViewer.cpp
#include "qcfViewer.h"

#include "qcfViewManager.h"

#include <QVBoxLayout>
#include <QMouseEvent>
#include <QMenu>
#include <QTimer>
#include <QLabel>
#include <QLineEdit>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QDoubleValidator>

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
    m_vtkWidget->setMouseTracking(true);
    m_vtkWidget->setFocusPolicy(Qt::StrongFocus);

    // Value box for the handles.
    m_valuePanel = new QWidget(m_vtkWidget);
    m_valuePanel->setObjectName("qcfValuePanel");
    m_valuePanel->setStyleSheet(
        "#qcfValuePanel { background: rgba(255,255,255,235); border: 1px solid #5a6a80; border-radius: 4px; }"
        "QLabel { color: #1a2230; }"
        "QLineEdit { border: 1px solid #9aa8ba; padding: 1px 3px; background: white; color: #10161f; }");
    auto* panelLayout = new QHBoxLayout(m_valuePanel);
    panelLayout->setContentsMargins(6, 4, 6, 4);
    panelLayout->setSpacing(6);
    m_valueLabel = new QLabel(m_valuePanel);
    m_valueEdit = new QLineEdit(m_valuePanel);
    m_valueEdit->setFixedWidth(80);
    m_valueEdit->setToolTip("Type a value and press Enter (Esc closes)");
    panelLayout->addWidget(m_valueLabel);
    panelLayout->addWidget(m_valueEdit);
    m_valuePanel->hide();
    m_valueEdit->installEventFilter(this);
    connect(m_valueEdit, &QLineEdit::returnPressed, this, [this]()
    {
        bool ok = false;
        const double value = m_valueEdit->text().trimmed().replace(',', '.').toDouble(&ok);
        if (ok)
            emit valueEntered(value);
    });
}

void qcfViewer::ShowValue(const QString& label, double value, int decimals, bool focus)
{
    m_valueLabel->setText(label);
    if (!m_valueEdit->hasFocus() || focus)
        m_valueEdit->setText(QString::number(value, 'f', decimals));
    m_valuePanel->adjustSize();
    if (!m_valuePanel->isVisible())
        PlaceValuePanel();
    m_valuePanel->show();
    m_valuePanel->raise();
    if (focus)
    {
        m_valueEdit->setFocus();
        m_valueEdit->selectAll();
    }
}

void qcfViewer::HideValue()
{
    if (!m_valuePanel->isVisible())
        return;
    const bool hadFocus = m_valueEdit->hasFocus();
    m_valuePanel->hide();
    if (hadFocus)
        m_vtkWidget->setFocus();
}

void qcfViewer::PlaceValuePanel()
{
    QPoint position = m_lastMouse + QPoint(18, 18);
    position.setX(std::min(position.x(), m_vtkWidget->width() - m_valuePanel->width() - 4));
    position.setY(std::min(position.y(), m_vtkWidget->height() - m_valuePanel->height() - 4));
    m_valuePanel->move(std::max(position.x(), 4), std::max(position.y(), 4));
}

bool qcfViewer::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_valueEdit && event->type() == QEvent::KeyPress &&
        static_cast<QKeyEvent*>(event)->key() == Qt::Key_Escape)
    {
        HideValue();
        return true;
    }
    if (watched == m_vtkWidget)
    {
        const double ratio = m_vtkWidget->devicePixelRatioF();
        if (event->type() == QEvent::KeyPress)
        {
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Escape && m_valuePanel->isVisible())
            {
                HideValue();
                return true;
            }
            // Typing a number while dragging (or with the box open) goes
            // into the value box; the drag ends where it is.
            const QString text = key->text();
            const bool numeric = !text.isEmpty() && QString("0123456789.,-").contains(text[0]);
            if (numeric && (m_dragHandle >= 0 || m_valuePanel->isVisible()))
            {
                if (m_dragHandle >= 0)
                {
                    const int index = m_dragHandle;
                    m_dragHandle = -1;
                    emit handleReleased(index);
                }
                if (!m_valuePanel->isVisible())
                    return true;
                m_valueEdit->setFocus();
                m_valueEdit->setText(text);
                return true;
            }
        }
        if (event->type() == QEvent::MouseMove)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            m_lastMouse = mouse->position().toPoint();
            if (m_dragHandle >= 0)
            {
                const QPoint delta = m_lastMouse - m_dragStart;
                const double length2 = m_dragScreen[0] * m_dragScreen[0] + m_dragScreen[1] * m_dragScreen[1];
                const double offset = length2 > 1e-12
                    ? (delta.x() * m_dragScreen[0] + delta.y() * m_dragScreen[1]) / length2
                    : 0.0;
                emit handleDragged(m_dragHandle, offset);
                return true;
            }
            if (mouse->buttons() == Qt::NoButton)
            {
                const int x = static_cast<int>(m_lastMouse.x() * ratio);
                const int y = static_cast<int>((m_vtkWidget->height() - m_lastMouse.y()) * ratio);
                if (m_viewManager->HandleAt(x, y) >= 0)
                    m_vtkWidget->setCursor(Qt::SizeAllCursor);
                else
                    m_vtkWidget->unsetCursor();
            }
        }
        if (event->type() == QEvent::MouseButtonPress &&
            static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
        {
            auto* mouse = static_cast<QMouseEvent*>(event);
            const QPoint position = mouse->position().toPoint();
            m_lastMouse = position;
            HideValue();
            const int x = static_cast<int>(position.x() * ratio);
            const int y = static_cast<int>((m_vtkWidget->height() - position.y()) * ratio);
            const int index = m_viewManager->HandleAt(x, y);
            double sx = 0.0, sy = 0.0;
            if (index >= 0 && m_viewManager->HandleScreenDirection(index, sx, sy))
            {
                // Display pixels (y up) to Qt pixels (y down).
                m_dragScreen[0] = sx / ratio;
                m_dragScreen[1] = -sy / ratio;
                m_dragHandle = index;
                m_dragStart = position;
                m_vtkWidget->setFocus();
                emit handlePressed(index);
                return true; // not a rotation
            }
        }
        if (event->type() == QEvent::MouseButtonRelease && m_dragHandle >= 0 &&
            static_cast<QMouseEvent*>(event)->button() == Qt::LeftButton)
        {
            const int index = m_dragHandle;
            m_dragHandle = -1;
            emit handleReleased(index);
            return true;
        }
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
