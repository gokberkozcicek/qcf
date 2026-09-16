#pragma once
#include "TopoDS_Shape.hxx"
#include "qcfPoint3D.h"
class qcfGeometry
{
	public:
		qcfGeometry();
		~qcfGeometry();
		void SetShape(const TopoDS_Shape& shape) { m_shape = shape; }
		const TopoDS_Shape& GetShape() const { return m_shape; }
		void Id(int id) { m_id = id; }
		int Id() const { return m_id; }
		qcfPoint3D& Position() { return m_position; }
		void Position(const qcfPoint3D& position) { m_position = position; }
private:
	TopoDS_Shape m_shape;
	int m_id = 0;
	qcfPoint3D m_position;
};

