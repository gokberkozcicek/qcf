#pragma once
#include "qcfCustomActor.h"
#include <vtkRenderer.h>
#include <map>
#include <vector>
#include <BRepPrimAPI_MakeBox.hxx>
#include <TopoDS_Shape.hxx>

// OpenCascade -> VTK integration
#include <IVtkOCC_Shape.hxx>
#include <IVtkTools_ShapeDataSource.hxx>
#include <IVtkTools_ShapeObject.hxx>

// VTK
#include <vtkActor.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkSmartPointer.h>
class  qcfCustomRenderer
{
public:
    qcfCustomRenderer();
    ~qcfCustomRenderer();

    // Get the underlying VTK renderer
    vtkSmartPointer<vtkRenderer> GetVTKNativeRenderer() { return m_renderer; }

    // Set or replace the underlying VTK renderer
    void SetVTKNativeRenderer(vtkSmartPointer<vtkRenderer> renderer);

    // Add an actor
    void AddCustomActor(std::shared_ptr<qcfCustomActor> actor);

    // Remove an actor
    void RemoveCustomActor(int id);

    // Clear all actors
    void ClearAll();

    vtkSmartPointer<vtkActor> ConvertTopoDSShapeToVTKActor(TopoDS_Shape shape);
    // Adds the faces and edges actors of the shape and returns them.
    std::vector<vtkSmartPointer<vtkActor>> AddTopoDS_Shape(TopoDS_Shape shape);

    // Part and edge colours (GridGen palette).
    static constexpr double FaceColor[3] = { 0.70, 0.75, 0.80 };
    static constexpr double EdgeColor[3] = { 0.08, 0.10, 0.14 };

protected:
    vtkSmartPointer<vtkRenderer> m_renderer;
	std::map<int, std::shared_ptr<qcfCustomActor>> m_customActors;
};
