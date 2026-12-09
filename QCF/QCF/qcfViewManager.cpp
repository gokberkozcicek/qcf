#include "qcfViewManager.h"

#include <vtkNamedColors.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkCallbackCommand.h>
#include <vtkProperty.h>
#include <vtkCamera.h>
#include <vtkPropPicker.h>
#include <vtkCellPicker.h>
#include <vtkPropCollection.h>
#include <vtkCubeSource.h>
#include <vtkSphereSource.h>
#include <vtkOutlineSource.h>
#include <vtkPolyDataMapper.h>
#include <vtkActor.h>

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
        // VTK's own key commands (3: red-blue stereo, w/s: wireframe /
        // surface, e/q: exit, j/t: joystick / trackball, ...) are not
        // QCF's: swallow every character before the interactor style sees
        // it. QCF's shortcuts are Qt shortcuts and are not affected.
        auto swallowKeys = vtkSmartPointer<vtkCallbackCommand>::New();
        swallowKeys->SetCallback([](vtkObject*, unsigned long, void* clientData, void*)
        {
            static_cast<vtkCallbackCommand*>(clientData)->SetAbortFlag(1);
        });
        swallowKeys->SetClientData(swallowKeys.GetPointer());
        interactor->AddObserver(vtkCommand::CharEvent, swallowKeys, 1000.0f);
        m_renderWindow->StereoRenderOff();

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
    SetHighlight(shapes, std::vector<std::array<double, 3>>(shapes.size(), { 1.0, 0.55, 0.0 }));
}

void qcfViewManager::SetHighlight(
    const std::vector<TopoDS_Shape>& shapes,
    const std::vector<std::array<double, 3>>& colors)
{
    m_highlightRenderer->ClearAll();
    m_handleActors.clear();

    for (size_t i = 0; i < shapes.size(); ++i)
    {
        const TopoDS_Shape& shape = shapes[i];
        const std::array<double, 3> color = i < colors.size() ? colors[i] : std::array<double, 3>{ 1.0, 0.55, 0.0 };
        vtkSmartPointer<vtkActor> actor =
            m_highlightRenderer->ConvertTopoDSShapeToVTKActor(Displayed(shape));
        if (!actor)
            continue;

        actor->GetProperty()->SetColor(color[0], color[1], color[2]);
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

    // Stations whose shape did not change keep their actors (making them
    // again is the slow part); everything else is drawn anew.
    std::map<const qcfStation*, std::vector<vtkSmartPointer<vtkActor>>> kept;
    std::map<const qcfStation*, TopoDS_Shape> keptShapes;
    if (m_actorsSectionView == m_sectionView)
    {
        for (const auto& station : project->Stations())
        {
            const auto shape = m_stationShapes.find(station.get());
            if (shape != m_stationShapes.end() && shape->second.IsSame(station->Shape()) &&
                !station->Shape().IsNull())
            {
                kept[station.get()] = m_stationActors[station.get()];
                keptShapes[station.get()] = shape->second;
            }
        }
    }
    vtkRenderer* renderer = m_cadRenderer->GetVTKNativeRenderer();
    std::vector<vtkProp*> remove;
    vtkPropCollection* props = renderer->GetViewProps();
    props->InitTraversal();
    while (vtkProp* prop = props->GetNextProp())
    {
        bool keep = false;
        for (const auto& entry : kept)
            for (const auto& actor : entry.second)
                keep = keep || actor.GetPointer() == prop;
        if (!keep)
            remove.push_back(prop);
    }
    for (vtkProp* prop : remove)
        renderer->RemoveViewProp(prop);

    m_stationActors = kept;
    m_stationShapes = keptShapes;
    m_actorsSectionView = m_sectionView;
    for (const auto& station : project->Stations())
    {
        if (kept.count(station.get()))
            continue;
        const TopoDS_Shape shape = Displayed(station->Shape());
        if (!shape.IsNull())
        {
            m_stationActors[station.get()] = m_cadRenderer->AddTopoDS_Shape(shape);
            m_stationShapes[station.get()] = station->Shape();
        }
    }
    m_annotationRenderer->DrawStationNumbers(project);
    m_annotationRenderer->DrawTransferArrows(project);
    if (m_sectionView)
    {
        m_annotationRenderer->DrawTopViews(project);
        m_annotationRenderer->DrawSideDimensions(project);
    }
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
    double point[3];
    return PickPoint(x, y, point);
}

void qcfViewManager::ZoomFit()
{
    m_baseRenderer->ResetCamera();
    m_renderWindow->Render();
}

bool qcfViewManager::PickPoint(int x, int y, double point[3]) const
{
    // A ray cast against the part meshes. (The prop picker took the point
    // from the depth buffer, which the overlay layers - highlight,
    // annotations - share: in section view it often gave a point in front
    // of the part, and nothing was selected.)
    auto picker = vtkSmartPointer<vtkCellPicker>::New();
    picker->SetTolerance(0.0005);
    if (!picker->Pick(x, y, 0.0, m_baseRenderer) || !picker->GetActor())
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

void qcfViewManager::UpdateStation(const qcfStation* station)
{
    if (!station)
        return;
    vtkRenderer* renderer = m_cadRenderer->GetVTKNativeRenderer();
    for (const auto& actor : m_stationActors[station])
        renderer->RemoveActor(actor);
    const TopoDS_Shape shape = Displayed(station->Shape());
    m_stationActors[station] = shape.IsNull()
        ? std::vector<vtkSmartPointer<vtkActor>>()
        : m_cadRenderer->AddTopoDS_Shape(shape);
    m_stationShapes[station] = station->Shape();
    m_renderWindow->Render();
}

void qcfViewManager::SetHandles(const std::vector<qcfViewHandle>& handles, const double* bounds)
{
    for (const auto& actor : m_handleActors)
        m_selectionRenderer->RemoveActor(actor);
    m_handleActors.clear();
    m_handles = handles;

    if (bounds)
    {
        // Box around the section, like a box widget.
        auto outline = vtkSmartPointer<vtkOutlineSource>::New();
        outline->SetBounds(bounds[0], bounds[1], bounds[2], bounds[3], bounds[4], bounds[5]);
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(outline->GetOutputPort());
        auto actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        actor->GetProperty()->SetColor(1.0, 0.85, 0.2);
        actor->GetProperty()->SetLineWidth(1.5f);
        actor->GetProperty()->LightingOff();
        actor->PickableOff();
        m_handleActors.push_back(actor);
    }

    // Handle size: from the box, kept readable against the whole scene.
    double size = 1.0;
    if (bounds)
    {
        const double dx = bounds[1] - bounds[0], dy = bounds[3] - bounds[2], dz = bounds[5] - bounds[4];
        size = std::sqrt(dx * dx + dy * dy + dz * dz) * 0.06;
    }
    const double scene = SceneSize();
    if (scene > 0.0)
        size = std::min(std::max(size, scene * 0.004), scene * 0.012);

    for (const qcfViewHandle& handle : handles)
    {
        vtkSmartPointer<vtkPolyDataAlgorithm> source;
        if (handle.round)
        {
            auto sphere = vtkSmartPointer<vtkSphereSource>::New();
            sphere->SetCenter(handle.position[0], handle.position[1], handle.position[2]);
            sphere->SetRadius(size * 0.6);
            sphere->SetThetaResolution(20);
            sphere->SetPhiResolution(12);
            source = sphere;
        }
        else
        {
            auto cube = vtkSmartPointer<vtkCubeSource>::New();
            cube->SetCenter(handle.position[0], handle.position[1], handle.position[2]);
            cube->SetXLength(size);
            cube->SetYLength(size);
            cube->SetZLength(size);
            source = cube;
        }
        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(source->GetOutputPort());
        auto actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        if (handle.round)
            actor->GetProperty()->SetColor(0.85, 0.25, 0.85);
        else
            actor->GetProperty()->SetColor(0.15, 0.55, 1.0);
        actor->PickableOff();
        m_handleActors.push_back(actor);
    }

    for (const auto& actor : m_handleActors)
        m_selectionRenderer->AddActor(actor);
    m_renderWindow->Render();
}

void qcfViewManager::WorldToDisplay(const double world[3], double display[2]) const
{
    m_baseRenderer->SetWorldPoint(world[0], world[1], world[2], 1.0);
    m_baseRenderer->WorldToDisplay();
    double point[3];
    m_baseRenderer->GetDisplayPoint(point);
    display[0] = point[0];
    display[1] = point[1];
}

int qcfViewManager::HandleAt(int x, int y) const
{
    int best = -1;
    double bestDistance = 12.0 * 12.0; // pixels
    for (size_t i = 0; i < m_handles.size(); ++i)
    {
        double display[2];
        WorldToDisplay(m_handles[i].position, display);
        const double dx = display[0] - x, dy = display[1] - y;
        if (dx * dx + dy * dy < bestDistance)
        {
            bestDistance = dx * dx + dy * dy;
            best = static_cast<int>(i);
        }
    }
    return best;
}

bool qcfViewManager::HandleScreenDirection(int index, double& sx, double& sy) const
{
    if (index < 0 || index >= static_cast<int>(m_handles.size()))
        return false;
    const qcfViewHandle& handle = m_handles[index];
    const double end[3] = { handle.position[0] + handle.direction[0],
                            handle.position[1] + handle.direction[1],
                            handle.position[2] + handle.direction[2] };
    double a[2], b[2];
    WorldToDisplay(handle.position, a);
    WorldToDisplay(end, b);
    sx = b[0] - a[0];
    sy = b[1] - a[1];
    return true;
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
