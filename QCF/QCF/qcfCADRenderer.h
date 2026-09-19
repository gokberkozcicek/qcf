#pragma once
#include <qcfCustomRenderer.h>
#include "qcfGeometry.h"
class qcfCADRenderer :public qcfCustomRenderer
{
	public:
		qcfCADRenderer();
		~qcfCADRenderer();
		vtkSmartPointer<vtkActor> ConvertTopoDSShapeToVTKActor(TopoDS_Shape shape);
		void AddTopoDS_Shape(TopoDS_Shape shape);
};

