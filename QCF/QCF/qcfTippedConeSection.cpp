#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
#include "qcfTippedConeSection.h"

#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Vec.hxx>

#include <cmath>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
}

qcfTippedConeSection::qcfTippedConeSection()
{
    CreateShape();
}

qcfTippedConeSection::~qcfTippedConeSection()
{
}

double qcfTippedConeSection::TipHeight() const
{
    return m_d2 / 2.0 / std::tan(m_tipAngle * Pi / 360.0);
}

double qcfTippedConeSection::Height() const
{
    return m_length + TipHeight();
}

double qcfTippedConeSection::TransitionAngle() const
{
    return 2.0 * std::atan((m_d1 - m_d2) / 2.0 / m_length) * 180.0 / Pi;
}

void qcfTippedConeSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Dir direction = m_geometry->Direction();
    const gp_Ax2 frame(origin, direction);
    const gp_Vec radial(frame.XDirection());
    const gp_Vec axial(direction);

    // Half profile in the plane of the axis, revolved once around it:
    // axis start, D1, D2, tip.
    BRepBuilderAPI_MakePolygon profile;
    profile.Add(origin);
    profile.Add(origin.Translated(radial * (m_d1 / 2.0)));
    profile.Add(origin.Translated(radial * (m_d2 / 2.0) + axial * m_length));
    profile.Add(origin.Translated(axial * Height()));
    profile.Close();

    const TopoDS_Face face = BRepBuilderAPI_MakeFace(profile.Wire(), true).Face();
    BRepPrimAPI_MakeRevol revol(face, gp_Ax1(origin, direction), 2.0 * Pi);
    m_geometry->SetShape(revol.Shape());
}

std::vector<qcfSectionParameter> qcfTippedConeSection::OwnParameters() const
{
    return {
        { "d1", "Start diameter D1 (mm)", m_d1 },
        { "d2", "End diameter D2 (mm)", m_d2 },
        { "length", "Length D1 to D2 L (mm)", m_length },
        { "tipAngle", "Tip angle α (°)", m_tipAngle, 1.0, 179.0, false },
    };
}

std::vector<qcfSection::DerivedValue> qcfTippedConeSection::DerivedValues() const
{
    return {
        { "D1 to D2 angle (°)", TransitionAngle(), 2 },
        { "Tip height (mm)", TipHeight(), 3 },
    };
}

bool qcfTippedConeSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "d1") { m_d1 = value; return true; }
    if (key == "d2") { m_d2 = value; return true; }
    if (key == "length") { m_length = value; return true; }
    if (key == "tipAngle") { m_tipAngle = value; return true; }
    return false;
}

double qcfTippedConeSection::StartDiameter() const { return m_d1; }
double qcfTippedConeSection::EndDiameter() const { return m_d2; }
bool qcfTippedConeSection::SetDiameter(double d)
{
    // Scale the whole section: D2 and L keep their ratio to D1.
    if (!(d > 0.0))
        return false;
    const double scale = d / m_d1;
    m_d1 = d;
    m_d2 *= scale;
    m_length *= scale;
    CreateShape();
    return true;
}

std::vector<qcfSectionHandle> qcfTippedConeSection::Handles() const
{
    return {
        { "d1", m_d1 * 0.5, 0.0, false, false, [s = m_d1](double o) { return s + 2.0 * o; } },
        { "d2", m_d2 * 0.5, m_length, false, false, [s = m_d2](double o) { return s + 2.0 * o; } },
        { "length", -m_d2 * 0.5, m_length, true, false, [s = m_length](double o) { return s + o; } },
        { "tipAngle", 0.0, m_length + TipHeight(), true, true, [R = m_d2 * 0.5, h = TipHeight()](double o)
            { return 2.0 * std::atan(R / std::max(h + o, R * 0.01)) * 180.0 / M_PI; } },
    };
}
