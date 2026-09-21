#include "qcfCustomRenderer.h"



qcfCustomRenderer::qcfCustomRenderer()
{
    m_renderer =
        vtkSmartPointer<vtkRenderer>::New();
}

qcfCustomRenderer::~qcfCustomRenderer()
{
    m_renderer = nullptr;
}

void qcfCustomRenderer::SetVTKNativeRenderer(
    vtkSmartPointer<vtkRenderer> renderer)
{
    if (!renderer)
        return;

    m_renderer = renderer;
}

void qcfCustomRenderer::AddCustomActor(std::shared_ptr<qcfCustomActor> actor)
{
	m_customActors[actor->Id()] = actor;
}

void qcfCustomRenderer::RemoveCustomActor(int id)
{
    auto it = m_customActors.find(id);
    if (it != m_customActors.end())
    {
        m_customActors.erase(it);
	}
}


void qcfCustomRenderer::ClearAll()
{
    if (!m_renderer)
        return;

    m_renderer->RemoveAllViewProps();
}

vtkSmartPointer<vtkActor> qcfCustomRenderer::ConvertTopoDSShapeToVTKActor(TopoDS_Shape shape)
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

void qcfCustomRenderer::AddTopoDS_Shape(TopoDS_Shape shape)
{
    m_renderer->AddActor(ConvertTopoDSShapeToVTKActor(shape));
}
