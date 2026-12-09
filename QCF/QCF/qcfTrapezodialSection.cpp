#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
#include "qcfTrapezodialSection.h"
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <Precision.hxx>
#include <cmath>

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

    // MakeCone refuses equal radii: that is a cylinder.
    if (std::abs(r1 - r2) < Precision::Confusion())
    {
        m_geometry->SetShape(BRepPrimAPI_MakeCylinder(axis, r1, m_height).Shape());
        return;
    }

    BRepPrimAPI_MakeCone cone(
        axis,
        r1,
        r2,
        m_height
    );

    m_geometry->SetShape(cone.Shape());

}

std::vector<qcfSectionParameter> qcfTrapezodialSection::OwnParameters() const
{
    return {
        { "d1", "Start diameter D1 (mm)", m_d1 },
        { "d2", "End diameter D2 (mm)", m_d2 },
        { "height", "Height L (mm)", m_height },
    };
}

bool qcfTrapezodialSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "d1") { m_d1 = value; return true; }
    if (key == "d2") { m_d2 = value; return true; }
    if (key == "height") { m_height = value; return true; }
    return false;
}

double qcfTrapezodialSection::StartDiameter() const { return m_d1; }
double qcfTrapezodialSection::EndDiameter() const { return m_d2; }
bool qcfTrapezodialSection::SetDiameter(double d)
{
    // Starts as a cylinder of that diameter; D2 is then edited.
    return SetParameter("d1", d) && SetParameter("d2", d);
}

std::vector<qcfSectionHandle> qcfTrapezodialSection::Handles() const
{
    return {
        { "d1", m_d1 * 0.5, 0.0, false, false, [s = m_d1](double o) { return s + 2.0 * o; } },
        { "d2", m_d2 * 0.5, m_height, false, false, [s = m_d2](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
