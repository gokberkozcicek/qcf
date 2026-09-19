#include "qcfViewManager.h"
#include "qcfCADRenderer.h"

#include <vtkRenderer.h>
#include <vtkNamedColors.h>

qcfViewManager::qcfViewManager(
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow)
    : m_renderWindow(renderWindow)
{
    // --- Colors ---
    auto colors = vtkSmartPointer<vtkNamedColors>::New();

    // --- Base renderer ---
    m_baseRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_baseRenderer->SetLayer(0);

    // --- Overlay renderer ---
    m_overlayRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_overlayRenderer->SetLayer(1);
    m_overlayRenderer->SetInteractive(0);

    // --- Selection renderer ---
    m_selectionRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_selectionRenderer->SetLayer(2);
    m_selectionRenderer->SetInteractive(0);

    // --- Render window layers ---
    m_renderWindow->SetNumberOfLayers(3);

    m_renderWindow->AddRenderer(m_baseRenderer);
    m_renderWindow->AddRenderer(m_overlayRenderer);
    m_renderWindow->AddRenderer(m_selectionRenderer);

    // --- Share the same camera ---
    m_overlayRenderer->SetActiveCamera(
        m_baseRenderer->GetActiveCamera());

    m_selectionRenderer->SetActiveCamera(
        m_baseRenderer->GetActiveCamera());

    // --- CAD renderer ---
    m_cadRenderer = new qcfCADRenderer();
    m_cadRenderer->SetVTKNativeRenderer(m_baseRenderer);

}

qcfViewManager::~qcfViewManager()
{
    delete m_cadRenderer;
    m_cadRenderer = nullptr;
}

void qcfViewManager::SetProjectView(qcfProjectViewModel* project)
{
	m_cadRenderer->ClearAll();
    for(const auto& station : project->GetStations())
    {
        CADRenderer()->AddTopoDS_Shape(station->GetUnionShape());
	}
    CADRenderer()->GetVTKNativeRenderer()->ResetCamera();
    m_renderWindow->Render();
}
