#pragma once
#include "TopoDS_Shape.hxx"
class qcfGeometry
{
	public:
		qcfGeometry();
		~qcfGeometry();
		void SetShape(const TopoDS_Shape& shape) { m_shape = shape; }
		const TopoDS_Shape& GetShape() const { return m_shape; }
		void Id(int id) { m_id = id; }
		int Id() const { return m_id; }
private:
	TopoDS_Shape m_shape;
	int m_id = 0;
};

