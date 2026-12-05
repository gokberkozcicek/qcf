#pragma once
#include "TopoDS_Shape.hxx"
#include "TopoDS_Compound.hxx"
#include "BRep_Builder.hxx"

#include "qcfIdManager.h"
#include "TopoDS_Compound.hxx"
#include "gp_Dir.hxx"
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
		double Height() const;
		gp_Dir& Direction() { return m_dir; }
		void Direction(gp_Dir vec) { m_dir = vec; }
private:
	TopoDS_Shape m_shape;
	int m_id = 0;
	gp_Dir m_dir;

};

