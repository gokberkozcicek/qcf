#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
#include "qcfPointedConeSection.h"

#include <BRepPrimAPI_MakeCone.hxx>
#include <gp_Ax2.hxx>

#include <cmath>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
}

qcfPointedConeSection::qcfPointedConeSection()
{
    CreateShape();
}

qcfPointedConeSection::~qcfPointedConeSection()
{
}

double qcfPointedConeSection::Height() const
{
    return m_baseRadius / std::tan(m_angle * Pi / 360.0);
}

void qcfPointedConeSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Ax2 axis(origin, m_geometry->Direction());

    // Top radius 0: the cone closes in a point.
    BRepPrimAPI_MakeCone cone(axis, m_baseRadius, 0.0, Height());
    m_geometry->SetShape(cone.Shape());
}

std::vector<qcfSectionParameter> qcfPointedConeSection::OwnParameters() const
{
    return {
        { "diameter", "Base diameter D (mm)", 2.0 * m_baseRadius },
        { "angle", "Cone angle α (°)", m_angle, 1.0, 179.0, false },
    };
}

bool qcfPointedConeSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "diameter") { m_baseRadius = value / 2.0; return true; }
    if (key == "angle") { m_angle = value; return true; }
    return false;
}

double qcfPointedConeSection::StartDiameter() const { return 2.0 * m_baseRadius; }
// The tip is a point: a section on top of it continues from the base.
double qcfPointedConeSection::EndDiameter() const { return 2.0 * m_baseRadius; }
bool qcfPointedConeSection::SetDiameter(double d) { return SetParameter("diameter", d); }

std::vector<qcfSectionHandle> qcfPointedConeSection::Handles() const
{
    return {
        { "diameter", m_baseRadius, 0.0, false, false, [s = 2.0 * m_baseRadius](double o) { return s + 2.0 * o; } },
        { "angle", 0.0, Height(), true, true, [R = m_baseRadius, h = Height()](double o)
            { return 2.0 * std::atan(R / std::max(h + o, R * 0.01)) * 180.0 / M_PI; } },
    };
}
