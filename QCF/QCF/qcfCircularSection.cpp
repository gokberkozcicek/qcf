#include "qcfCircularSection.h"
#include "BRepPrimAPI_MakeCylinder.hxx"
qcfCircularSection::qcfCircularSection()
{
	CreateShape();
}

qcfCircularSection::qcfCircularSection(double radius, double height)
{
	m_radius = radius;
	m_height = height;
	CreateShape();
}

qcfCircularSection::~qcfCircularSection()
{
}

void qcfCircularSection::CreateShape()
{
    gp_Pnt origin(
        m_position.X(),
        m_position.Y(),
        m_position.Z()
    );

    gp_Ax2 axis(origin, gp_Dir(0, 0, 1));

    BRepPrimAPI_MakeCylinder cylinder(
        axis,
        m_radius,
        m_height
    );
    TopoDS_Shape cylinderShape = cylinder.Shape();
    m_geometry->SetShape(cylinderShape);

}
