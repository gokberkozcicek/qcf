// qcfViewer.cpp
#include "qcfViewer.h"

#include "qcfViewManager.h"

#include <QVBoxLayout>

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
        std::make_unique<qcfViewManager>(renderWindow);
}

qcfViewer::~qcfViewer() = default;
