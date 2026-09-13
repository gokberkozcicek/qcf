#include "qcfCADRenderer.h"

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


qcfCADRenderer::qcfCADRenderer()
    : qcfCustomRenderer()
{
}


qcfCADRenderer::~qcfCADRenderer()
{
}


void qcfCADRenderer::AddDumyShape()
{
    // ---------------------------------------------------------
    // 1. Create an OpenCascade shape
    // ---------------------------------------------------------

    BRepPrimAPI_MakeBox boxMaker(10.0, 20.0, 30.0);

    TopoDS_Shape boxShape = boxMaker.Shape();

    if (boxShape.IsNull())
        return;


    // ---------------------------------------------------------
    // 2. Wrap TopoDS_Shape with IVtkOCC_Shape
    // ---------------------------------------------------------

    IVtkOCC_Shape::Handle occShape =
        new IVtkOCC_Shape(boxShape);


    // ---------------------------------------------------------
    // 3. Create OCCT -> VTK data source
    // ---------------------------------------------------------

    auto shapeSource =
        vtkSmartPointer<IVtkTools_ShapeDataSource>::New();

    shapeSource->SetShape(occShape);


    // ---------------------------------------------------------
    // 4. Create VTK mapper
    // ---------------------------------------------------------

    auto mapper =
        vtkSmartPointer<vtkPolyDataMapper>::New();

    mapper->SetInputConnection(
        shapeSource->GetOutputPort());


    // ---------------------------------------------------------
    // 5. Create VTK actor
    // ---------------------------------------------------------

    auto actor =
        vtkSmartPointer<vtkActor>::New();

    actor->SetMapper(mapper);


    // ---------------------------------------------------------
    // 6. Appearance
    // ---------------------------------------------------------

    actor->GetProperty()->SetColor(
        0.2,
        0.6,
        0.9
    );

    // Show CAD edges
    actor->GetProperty()->EdgeVisibilityOn();

    actor->GetProperty()->SetEdgeColor(
        0.05,
        0.05,
        0.05
    );


    // ---------------------------------------------------------
    // 7. Keep OCC <-> VTK relationship
    // ---------------------------------------------------------

    IVtkTools_ShapeObject::SetShapeSource(
        shapeSource,
        actor
    );


    // ---------------------------------------------------------
    // 8. Add actor to VTK renderer
    // ---------------------------------------------------------

    if (m_renderer)
    {
        m_renderer->AddActor(actor);

        m_renderer->ResetCamera();
    }
}

vtkSmartPointer<vtkActor> qcfCADRenderer::ConvertTopoDSShapeToVTKActor(std::shared_ptr<qcfGeometry> geometry)
{
    if (!geometry)
        return nullptr;

    const TopoDS_Shape& shape = geometry->GetShape();

    if (shape.IsNull())
        return nullptr;

    // ---------------------------------------------------------
    // 1. Wrap OpenCascade shape
    // ---------------------------------------------------------

    IVtkOCC_Shape::Handle occShape =
        new IVtkOCC_Shape(shape);

    // ---------------------------------------------------------
    // 2. Create OCCT -> VTK data source
    // ---------------------------------------------------------

    auto shapeSource =
        vtkSmartPointer<IVtkTools_ShapeDataSource>::New();

    shapeSource->SetShape(occShape);

    // ---------------------------------------------------------
    // 3. Create VTK mapper
    // ---------------------------------------------------------

    auto mapper =
        vtkSmartPointer<vtkPolyDataMapper>::New();

    mapper->SetInputConnection(
        shapeSource->GetOutputPort());

    // ---------------------------------------------------------
    // 4. Create VTK actor
    // ---------------------------------------------------------

    auto actor =
        vtkSmartPointer<vtkActor>::New();

    actor->SetMapper(mapper);

    // ---------------------------------------------------------
    // 5. Appearance
    // ---------------------------------------------------------

    actor->GetProperty()->SetColor(
        0.2,
        0.6,
        0.9
    );

    actor->GetProperty()->EdgeVisibilityOn();

    actor->GetProperty()->SetEdgeColor(
        0.05,
        0.05,
        0.05
    );

    // ---------------------------------------------------------
    // 6. Keep OCC <-> VTK relationship alive
    // ---------------------------------------------------------

    IVtkTools_ShapeObject::SetShapeSource(
        shapeSource,
        actor
    );

    return actor;
}