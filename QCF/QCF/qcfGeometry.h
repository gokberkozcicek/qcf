#pragma once
#include "TopoDS_Shape.hxx"
#include "TopoDS_Compound.hxx"
#include "BRep_Builder.hxx"

#include "qcfIdManager.h"
#include "TopoDS_Compound.hxx"
class qcfGeometry
{
	public:
		qcfGeometry();
		~qcfGeometry();
		void SetShape(const TopoDS_Shape& shape) {
			m_shape = shape; 
		}
		const TopoDS_Shape& GetShape() const { return m_shape; }
		int Id() const { return m_id; }
		double Height();
private:
	TopoDS_Shape m_shape;
	int m_id = 0;

};

