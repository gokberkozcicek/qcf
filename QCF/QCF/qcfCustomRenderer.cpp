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
