#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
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

    gp_Ax2 axis(origin, m_geometry->Direction());

    BRepPrimAPI_MakeCylinder cylinder(
        axis,
        m_radius,
        m_height
    );
    TopoDS_Shape cylinderShape = cylinder.Shape();
    // Taper and fillet of the end faces.
    cylinderShape = qcfSectionEnds::Finish(cylinderShape, origin, m_geometry->Direction(),
        m_height, m_radius, m_bottom, m_top);
    m_geometry->SetShape(cylinderShape);

}

std::vector<qcfSectionParameter> qcfCircularSection::OwnParameters() const
{
	std::vector<qcfSectionParameter> parameters = {
		{ "diameter", "Diameter D (mm)", 2.0 * m_radius },
		{ "height", "Height L (mm)", m_height },
	};
	qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
	return parameters;
}

bool qcfCircularSection::ApplyParameter(const std::string& key, double value)
{
	if (key == "diameter") { m_radius = value / 2.0; return true; }
	if (key == "height") { m_height = value; return true; }
	return qcfSectionEnds::Apply(key, value, m_bottom, m_top, m_radius * 0.9);
}

double qcfCircularSection::StartDiameter() const { return 2.0 * m_radius; }
double qcfCircularSection::EndDiameter() const { return 2.0 * m_radius; }
bool qcfCircularSection::SetDiameter(double d) { return SetParameter("diameter", d); }

std::vector<qcfSectionHandle> qcfCircularSection::Handles() const
{
    return {
        { "diameter", m_radius, m_height * 0.5, false, false, [s = 2.0 * m_radius](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
