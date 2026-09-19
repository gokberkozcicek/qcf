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


vtkSmartPointer<vtkActor> qcfCADRenderer::ConvertTopoDSShapeToVTKActor(TopoDS_Shape shape)
{
  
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

    // ---------------------------------------------------------
    // 6. Keep OCC <-> VTK relationship alive
    // ---------------------------------------------------------

    IVtkTools_ShapeObject::SetShapeSource(
        shapeSource,
        actor
    );

    return actor;
}

void qcfCADRenderer::AddTopoDS_Shape(TopoDS_Shape shape)
{
    m_renderer->AddActor(ConvertTopoDSShapeToVTKActor(shape));
}
