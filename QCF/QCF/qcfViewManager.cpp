#include "qcfViewManager.h"

#include <vtkNamedColors.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkProperty.h>
#include <vtkCamera.h>
#include <vtkPropPicker.h>

#include <cmath>

#include <BRepAlgoAPI_Cut.hxx>
#include <BRepBndLib.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Bnd_Box.hxx>
#include <Standard_Failure.hxx>


qcfViewManager::qcfViewManager(
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow)
    : m_renderWindow(renderWindow)
{
    // ---------------------------------------------------------
    // Colors
    // ---------------------------------------------------------
    auto colors = vtkSmartPointer<vtkNamedColors>::New();

    // ---------------------------------------------------------
    // Base renderer
    // ---------------------------------------------------------
    m_baseRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_baseRenderer->SetLayer(0);

    // Gradient background as in GridGen: dark blue-grey at the bottom,
    // light grey at the top.
    m_baseRenderer->GradientBackgroundOn();
    m_baseRenderer->SetBackground(0.32, 0.34, 0.43);
    m_baseRenderer->SetBackground2(0.82, 0.85, 0.90);

    // ---------------------------------------------------------
    // Overlay renderer
    // ---------------------------------------------------------
    m_overlayRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_overlayRenderer->SetLayer(1);
    m_overlayRenderer->SetInteractive(0);

    // ---------------------------------------------------------
    // Selection renderer
    // ---------------------------------------------------------
    m_selectionRenderer = vtkSmartPointer<vtkRenderer>::New();
    m_selectionRenderer->SetLayer(2);
    m_selectionRenderer->SetInteractive(0);

    // ---------------------------------------------------------
    // Render window layers
    // ---------------------------------------------------------
    m_renderWindow->SetNumberOfLayers(3);

    m_renderWindow->AddRenderer(m_baseRenderer);
    m_renderWindow->AddRenderer(m_overlayRenderer);
    m_renderWindow->AddRenderer(m_selectionRenderer);

    // ---------------------------------------------------------
    // Share the same camera
    // ---------------------------------------------------------
    m_overlayRenderer->SetActiveCamera(
        m_baseRenderer->GetActiveCamera());

    m_selectionRenderer->SetActiveCamera(
        m_baseRenderer->GetActiveCamera());

    // ---------------------------------------------------------
    // Global coordinate system
    // ---------------------------------------------------------
    m_axesActor =
        vtkSmartPointer<vtkAxesActor>::New();

    m_axesActor->SetTotalLength(
        1.0,
        1.0,
        1.0);

    m_axesActor->SetShaftTypeToCylinder();
    m_axesActor->SetCylinderRadius(0.02);
    m_axesActor->SetConeRadius(0.05);

    // ---------------------------------------------------------
    // Orientation marker
    // ---------------------------------------------------------
    m_orientationWidget =
        vtkSmartPointer<vtkOrientationMarkerWidget>::New();

    m_orientationWidget->SetOrientationMarker(
        m_axesActor);

    auto* interactor =
        m_renderWindow->GetInteractor();

    if (interactor)
    {
        // Set interactor FIRST
        m_orientationWidget->SetInteractor(
            interactor);

        // Bottom-left corner
        //
        // xmin = 0.00
        // ymin = 0.00
        // xmax = 0.15
        // ymax = 0.15
        //
        // This makes the widget occupy 15%
        // of the viewport.
        m_orientationWidget->SetViewport(
            0.0,
            0.0,
            0.15,
            0.15);

        // Enable FIRST
        m_orientationWidget->SetEnabled(1);

        // InteractiveOff MUST be AFTER SetEnabled()
        m_orientationWidget->InteractiveOff();
    }

    // ---------------------------------------------------------
    // CAD renderer
    // ---------------------------------------------------------
    m_cadRenderer =
        new qcfCADRenderer();

    m_cadRenderer->SetVTKNativeRenderer(
        m_baseRenderer);

    m_annotationRenderer = new qcfAnnotationRenderer();
    m_annotationRenderer->SetVTKNativeRenderer(
        m_baseRenderer);

    // Selected items are drawn on the top layer, so a punch or die section
    // inside the work piece is visible too.
    m_highlightRenderer = new qcfCustomRenderer();
    m_highlightRenderer->SetVTKNativeRenderer(
        m_selectionRenderer);
}


qcfViewManager::~qcfViewManager()
{
    if (m_orientationWidget)
    {
        m_orientationWidget->SetEnabled(0);
    }

    delete m_cadRenderer;
    m_cadRenderer = nullptr;

    delete m_annotationRenderer;
    m_annotationRenderer = nullptr;

    delete m_highlightRenderer;
    m_highlightRenderer = nullptr;
}


void qcfViewManager::SetHighlight(
    const std::vector<TopoDS_Shape>& shapes)
{
    m_highlightRenderer->ClearAll();

    for (const TopoDS_Shape& shape : shapes)
    {
        vtkSmartPointer<vtkActor> actor =
            m_highlightRenderer->ConvertTopoDSShapeToVTKActor(Displayed(shape));
        if (!actor)
            continue;

        actor->GetProperty()->SetColor(1.0, 0.55, 0.0);
        actor->GetProperty()->SetOpacity(0.6);
        actor->PickableOff();
        m_selectionRenderer->AddActor(actor);
    }

    m_renderWindow->Render();
}


void qcfViewManager::SetProjectView(
    const qcfProject* project,
    bool resetCamera)
{
    if (!project)
        return;

    m_cadRenderer->ClearAll();

    for (const auto& station : project->Stations())
    {
        const TopoDS_Shape shape = Displayed(station->Shape());
        if (!shape.IsNull())
            m_cadRenderer->AddTopoDS_Shape(shape);
    }
    m_annotationRenderer->DrawStationNumbers(project);
    m_annotationRenderer->DrawTransferArrows(project);
    if (m_sectionView)
        m_annotationRenderer->DrawTopViews(project);
    // Fit CAD geometry to the camera
    if (resetCamera)
    {
        m_baseRenderer->ResetCamera();
    }
    else
    {
        // Geometry may have grown: keep the view, only fix the clipping range.
        m_baseRenderer->ResetCameraClippingRange();
    }
    
    m_renderWindow->Render();
}


void qcfViewManager::SetShowVolumes(bool on)
{
    m_annotationRenderer->ShowVolumes = on;
}

void qcfViewManager::SetShowDimensions(bool on)
{
    m_annotationRenderer->ShowDimensions = on;
}

bool qcfViewManager::ShowDimensions() const
{
    return m_annotationRenderer->ShowDimensions;
}

bool qcfViewManager::ShowVolumes() const
{
    return m_annotationRenderer->ShowVolumes;
}

bool qcfViewManager::HasGeometryAt(int x, int y) const
{
    auto picker = vtkSmartPointer<vtkPropPicker>::New();
    return picker->Pick(x, y, 0.0, m_baseRenderer) != 0;
}

void qcfViewManager::ZoomFit()
{
    m_baseRenderer->ResetCamera();
    m_renderWindow->Render();
}

bool qcfViewManager::PickPoint(int x, int y, double point[3]) const
{
    auto picker = vtkSmartPointer<vtkPropPicker>::New();
    if (!picker->Pick(x, y, 0.0, m_baseRenderer))
        return false;
    picker->GetPickPosition(point);
    return true;
}

double qcfViewManager::SceneSize() const
{
    double bounds[6];
    m_baseRenderer->ComputeVisiblePropBounds(bounds);
    if (bounds[0] > bounds[1])
        return 0.0;
    const double dx = bounds[1] - bounds[0];
    const double dy = bounds[3] - bounds[2];
    const double dz = bounds[5] - bounds[4];
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void qcfViewManager::SetView(double dx, double dy, double dz, double upX, double upY, double upZ)
{
    vtkCamera* camera = m_baseRenderer->GetActiveCamera();
    camera->SetFocalPoint(0.0, 0.0, 0.0);
    camera->SetPosition(dx, dy, dz);
    camera->SetViewUp(upX, upY, upZ);
    m_baseRenderer->ResetCamera();
    m_renderWindow->Render();
}

void qcfViewManager::FrontView()
{
    SetView(0.0, -1.0, 0.0, 0.0, 0.0, 1.0);
}

TopoDS_Shape qcfViewManager::Displayed(
    const TopoDS_Shape& shape) const
{
    if (!m_sectionView || shape.IsNull())
        return shape;

    Bnd_Box box;
    BRepBndLib::Add(shape, box);
    if (box.IsVoid())
        return shape;

    double xmin, ymin, zmin, xmax, ymax, zmax;
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    if (ymin >= 0.0)
        return shape;

    // Remove the half towards the viewer (y < 0); the cut faces show the
    // profile of the part.
    try
    {
        const double margin = 1.0;
        const TopoDS_Shape half = BRepPrimAPI_MakeBox(
            gp_Pnt(xmin - margin, ymin - margin, zmin - margin),
            gp_Pnt(xmax + margin, 0.0, zmax + margin)).Shape();

        BRepAlgoAPI_Cut cut(shape, half);
        if (cut.IsDone() && !cut.HasErrors())
            return cut.Shape();
    }
    catch (const Standard_Failure&)
    {
    }
    return shape;
}
