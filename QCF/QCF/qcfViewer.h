// qcfViewer.h
#pragma once

#include <QWidget>
#include <QVTKOpenGLNativeWidget.h>

#include <memory>
#include <QPoint>

#include "qcfViewManager.h"

class qcfViewer : public QWidget
{
    Q_OBJECT

public:
    explicit qcfViewer(QWidget* parent = nullptr);
    ~qcfViewer() override;
    std::shared_ptr<qcfViewManager> ViewManager() { return m_viewManager; }

signals:
    // A left click (not a drag) that hit no geometry.
    void emptySpaceClicked();
    // A left click on a part: the surface point under the cursor, and
    // whether Ctrl was held (add to the selection).
    void geometryClicked(double x, double y, double z, bool addToSelection);
    // A handle of the selected section: pressed, dragged by offset mm
    // along its direction (from where it was pressed), released.
    void handlePressed(int index);
    void handleDragged(int index, double offset);
    void handleReleased(int index);
    // A value typed into the value box and confirmed with Enter.
    void valueEntered(double value);

public:
    // Fits all parts into the view, keeping the view direction.
    void ZoomFit();
    // Value box next to the cursor: "label" and the value. With focus the
    // value is selected for typing.
    void ShowValue(const QString& label, double value, int decimals, bool focus);
    void HideValue();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QVTKOpenGLNativeWidget* m_vtkWidget = nullptr;
    std::shared_ptr<qcfViewManager> m_viewManager;
    QPoint m_pressPosition;
    QPoint m_rightPressPosition;
    QPoint m_lastMouse;
    int m_dragHandle = -1;
    QPoint m_dragStart;
    double m_dragScreen[2] = { 0.0, 0.0 }; // Qt pixels per mm
    QWidget* m_valuePanel = nullptr;
    class QLabel* m_valueLabel = nullptr;
    class QLineEdit* m_valueEdit = nullptr;
    void PlaceValuePanel();
};
