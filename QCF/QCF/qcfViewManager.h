#pragma once
#include <array>

#include <memory>
#include <vector>
#include <map>

#include <TopoDS_Shape.hxx>

#include <vtkSmartPointer.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkRenderer.h>
#include <vtkAxesActor.h>
#include <vtkOrientationMarkerWidget.h>

#include "qcfCADRenderer.h"
#include "qcfAnnotationRenderer.h"
#include "qcfProject.h"

// A drag handle in world coordinates.
struct qcfViewHandle
{
    double position[3];
    double direction[3];  // unit, the drag direction
    bool round = false;   // ball (angle) instead of cube
};

class qcfViewManager
{
public:
    explicit qcfViewManager(
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow);

    ~qcfViewManager();

    void SetProjectView(
        const qcfProject* project,
        bool resetCamera = true);

    // Section view: shapes are drawn cut in half along the XZ plane
    // (the y < 0 half removed). Takes effect at the next SetProjectView.
    void SetSectionView(bool on) { m_sectionView = on; }
    bool SectionView() const { return m_sectionView; }

    // True when a station shape is drawn at the display position (device
    // pixels, origin bottom left). Labels and arrows do not count.
    bool HasGeometryAt(int x, int y) const;
    // Handles of the selected section and the box around it (bounds:
    // xmin, xmax, ymin, ymax, zmin, zmax); none hides them.
    // Redraws one station only (while a handle is dragged); labels and
    // top views wait for the next SetProjectView.
    void UpdateStation(const qcfStation* station);
    void SetHandles(const std::vector<qcfViewHandle>& handles, const double* bounds);
    // Index of the handle at the display position (VTK pixels), or -1.
    int HandleAt(int x, int y) const;
    // Display pixels (x right, y up) moved per mm along handle i's direction.
    bool HandleScreenDirection(int index, double& sx, double& sy) const;
    // The nearest visible part surface at the display position (z-buffer
    // pick); false over the background. Labels and arrows are skipped.
    bool PickPoint(int x, int y, double point[3]) const;
    // Size of everything drawn (diagonal of the bounds), for tolerances.
    double SceneSize() const;

    // Fits everything into the view without turning the camera.
    void ZoomFit();

    // Looks along -(dx, dy, dz) (the camera sits on that side) with the
    // given up direction, and fits everything.
    void SetView(double dx, double dy, double dz, double upX, double upY, double upZ);

    // Looks at the XZ plane from -Y with Z up (stations left to right).
    void FrontView();

    // Writes station volumes under the station numbers (next SetProjectView).
    void SetShowVolumes(bool on);
    void SetShowDimensions(bool on);
    bool ShowDimensions() const;
    bool ShowVolumes() const;

    // Draws the shapes highlighted on top of the model (selection layer),
    // replacing the previous highlight. An empty list clears it.
    void SetHighlight(const std::vector<TopoDS_Shape>& shapes);
    // The same with a colour (r, g, b in 0..1) per shape.
    void SetHighlight(const std::vector<TopoDS_Shape>& shapes, const std::vector<std::array<double, 3>>& colors);

    qcfCADRenderer* CADRenderer() const
    {
        return m_cadRenderer;
    }

private:
    // The shape as drawn: cut in half in section view.
    TopoDS_Shape Displayed(const TopoDS_Shape& shape) const;

    bool m_sectionView = false;
    std::vector<qcfViewHandle> m_handles;
    std::map<const qcfStation*, std::vector<vtkSmartPointer<vtkActor>>> m_stationActors;
    // Shape each station's actors were made from, and the section view
    // state they were made with: the same again reuses the actors.
    std::map<const qcfStation*, TopoDS_Shape> m_stationShapes;
    bool m_actorsSectionView = false;
    std::vector<vtkSmartPointer<vtkActor>> m_handleActors;
    void WorldToDisplay(const double world[3], double display[2]) const;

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
