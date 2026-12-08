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

public:
    // Fits all parts into the view, keeping the view direction.
    void ZoomFit();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    QVTKOpenGLNativeWidget* m_vtkWidget = nullptr;
    std::shared_ptr<qcfViewManager> m_viewManager;
    QPoint m_pressPosition;
    QPoint m_rightPressPosition;
};
