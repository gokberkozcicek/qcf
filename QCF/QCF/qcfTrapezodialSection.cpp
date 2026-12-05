#include "qcfTrapezodialSection.h"
#include <BRepPrimAPI_MakeCone.hxx>

qcfTrapezodialSection::qcfTrapezodialSection()
{
	CreateShape();
}

qcfTrapezodialSection::qcfTrapezodialSection(double d1, double d2, double height)
{
	m_d1 = d1;
	m_d2 = d2;
	m_height = height;
	CreateShape();


}

qcfTrapezodialSection::~qcfTrapezodialSection()
{
}

void qcfTrapezodialSection::CreateShape()
{

    gp_Pnt origin(
        m_position.X(),
        m_position.Y(),
        m_position.Z()
    );

    gp_Dir direction = m_geometry->Direction();

    gp_Ax2 axis(origin, direction);

    const double r1 = m_d1 / 2.0;
    const double r2 = m_d2 / 2.0;

    BRepPrimAPI_MakeCone cone(
        axis,
        r1,
        r2,
        m_height
    );

    m_geometry->SetShape(cone.Shape());

}
