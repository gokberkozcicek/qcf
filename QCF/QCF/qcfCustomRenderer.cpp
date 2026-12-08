#include "qcfCustomRenderer.h"

#include <IVtkTools_DisplayModeFilter.hxx>
#include <vtkMapper.h>



qcfCustomRenderer::qcfCustomRenderer()
{
    // Faces are pushed back in depth so the edge actors draw on top.
    vtkMapper::SetResolveCoincidentTopologyToPolygonOffset();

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

    // Shaded faces only: the edges get their own actor (AddTopoDS_Shape).
    auto displayMode =
        vtkSmartPointer<IVtkTools_DisplayModeFilter>::New();
    displayMode->SetInputConnection(shapeSource->GetOutputPort());
    displayMode->SetDisplayMode(DM_Shading);
    displayMode->SetFaceBoundaryDraw(false);

    auto mapper =
        vtkSmartPointer<vtkPolyDataMapper>::New();

    mapper->SetInputConnection(
        displayMode->GetOutputPort());

    // ---------------------------------------------------------
    // 4. Create VTK actor
    // ---------------------------------------------------------

    auto actor =
        vtkSmartPointer<vtkActor>::New();

    actor->SetMapper(mapper);

    // ---------------------------------------------------------
    // 5. Appearance
    // ---------------------------------------------------------

    // Same palette as GridGen.
    actor->GetProperty()->SetColor(
        FaceColor[0],
        FaceColor[1],
        FaceColor[2]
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

std::vector<vtkSmartPointer<vtkActor>> qcfCustomRenderer::AddTopoDS_Shape(TopoDS_Shape shape)
{
    vtkSmartPointer<vtkActor> faces = ConvertTopoDSShapeToVTKActor(shape);
    if (!faces)
        return {};
    m_renderer->AddActor(faces);

    // Dark topological edges on the same shape source (no iso-lines, no
    // seam edges), as in GridGen.
    vtkSmartPointer<IVtkTools_ShapeDataSource> source = IVtkTools_ShapeObject::GetShapeSource(faces);
    if (!source)
        return { faces };

    auto edgeFilter = vtkSmartPointer<IVtkTools_DisplayModeFilter>::New();
    edgeFilter->SetInputConnection(source->GetOutputPort());
    IVtk_IdTypeMap edgeTypes;
    edgeTypes.Add(MT_FreeEdge);
    edgeTypes.Add(MT_BoundaryEdge);
    edgeTypes.Add(MT_SharedEdge);
    edgeFilter->SetMeshTypesForMode(DM_Wireframe, edgeTypes);
    edgeFilter->SetDisplayMode(DM_Wireframe);

    auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
    mapper->SetInputConnection(edgeFilter->GetOutputPort());
    mapper->ScalarVisibilityOff();

    auto edges = vtkSmartPointer<vtkActor>::New();
    edges->SetMapper(mapper);
    edges->PickableOff();
    vtkProperty* property = edges->GetProperty();
    property->SetColor(EdgeColor[0], EdgeColor[1], EdgeColor[2]);
    property->SetLineWidth(1.5f);
    property->LightingOff();
    m_renderer->AddActor(edges);
    return { faces, edges };
}
