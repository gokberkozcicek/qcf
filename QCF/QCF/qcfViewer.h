// qcfViewer.h
#pragma once

#include <QWidget>
#include <QVTKOpenGLNativeWidget.h>

#include <memory>

#include "qcfViewManager.h"

class qcfViewer : public QWidget
{
    Q_OBJECT

public:
    explicit qcfViewer(QWidget* parent = nullptr);
    ~qcfViewer() override;
    std::shared_ptr<qcfViewManager> ViewManager() { return m_viewManager; }

private:
    QVTKOpenGLNativeWidget* m_vtkWidget = nullptr;
    std::shared_ptr<qcfViewManager> m_viewManager;
};
