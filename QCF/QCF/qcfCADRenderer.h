#pragma once
#include <qcfCustomRenderer.h>
#include "qcfGeometry.h"
class qcfCADRenderer :public qcfCustomRenderer
{
	public:
		qcfCADRenderer();
		~qcfCADRenderer();
		void AddDumyShape();
		vtkSmartPointer<vtkActor> ConvertTopoDSShapeToVTKActor(std::shared_ptr< qcfGeometry> geometry);

};

