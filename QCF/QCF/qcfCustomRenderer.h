#pragma once
#include "qcfCustomActor.h"
#include <vtkRenderer.h>
#include <map>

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

protected:
    vtkSmartPointer<vtkRenderer> m_renderer;
	std::map<int, std::shared_ptr<qcfCustomActor>> m_customActors;
};
