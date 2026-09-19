// qcfViewManager.h
#pragma once

#include <memory>

#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkSmartPointer.h>
#include "qcfCADRenderer.h"
#include "qcfProjectViewModel.h"

class qcfViewManager
{
public:
    explicit qcfViewManager(
        vtkSmartPointer<vtkGenericOpenGLRenderWindow> renderWindow);
	qcfCADRenderer* CADRenderer() const { return m_cadRenderer; }
    ~qcfViewManager();
	void SetProjectView(qcfProjectViewModel* project);
private:
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    qcfCADRenderer* m_cadRenderer=nullptr;
	vtkSmartPointer<vtkRenderer> m_baseRenderer = nullptr;
	vtkSmartPointer<vtkRenderer> m_overlayRenderer = nullptr;
	vtkSmartPointer<vtkRenderer> m_selectionRenderer = nullptr;
};
