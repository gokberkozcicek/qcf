#pragma once

#include <memory>
#include <vector>

#include <TopoDS_Shape.hxx>

#include <vtkSmartPointer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>

#include "qcfCADRenderer.h"
#include "qcfAnnotationRenderer.h"
#include "qcfProject.h"

class qcfViewManager
{
public:
    explicit qcfViewManager(
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow);

    ~qcfViewManager();

    void SetProjectView(
        const qcfProject* project,
        bool resetCamera = true);

    // Draws the shapes highlighted on top of the model (selection layer),
    // replacing the previous highlight. An empty list clears it.
    void SetHighlight(const std::vector<TopoDS_Shape>& shapes);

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
    qcfCustomRenderer* m_highlightRenderer = nullptr;

    // Fixed bottom-left XYZ orientation gizmo
    vtkSmartPointer<vtkAxesActor>
        m_axesActor;

    vtkSmartPointer<vtkOrientationMarkerWidget>
        m_orientationWidget;
};
