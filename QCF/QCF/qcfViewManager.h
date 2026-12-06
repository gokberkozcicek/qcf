#pragma once

#include <memory>

#include <vtkSmartPointer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>

#include "qcfCADRenderer.h"
#include "qcfAnnotationRenderer.h"
#include "qcfProjectViewModel.h"

class qcfViewManager
{
public:
    explicit qcfViewManager(
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow);

    ~qcfViewManager();

    void SetProjectView(
        qcfProjectViewModel* project,
        bool resetCamera = true);

    qcfCADRenderer* CADRenderer() const
    {
        return m_cadRenderer;
    }

private:
    vtkSmartPointer<vtkGenericOpenGLRenderWindow>
        m_renderWindow;

    vtkSmartPointer<vtkRenderer>
        m_baseRenderer;

    vtkSmartPointer<vtkRenderer>
        m_overlayRenderer;

    vtkSmartPointer<vtkRenderer>
        m_selectionRenderer;

    qcfCADRenderer* m_cadRenderer = nullptr;
    qcfAnnotationRenderer* m_annotationRenderer = nullptr;

    // Fixed bottom-left XYZ orientation gizmo
    vtkSmartPointer<vtkAxesActor>
        m_axesActor;

    vtkSmartPointer<vtkOrientationMarkerWidget>
        m_orientationWidget;
};
