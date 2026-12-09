#define _USE_MATH_DEFINES
#include "qcfDCylinderSection.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Standard_Failure.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstdio>

qcfDCylinderSection::qcfDCylinderSection()
{
    CreateShape();
}

void qcfDCylinderSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Dir direction = m_geometry->Direction();
    // Flat facing +X (seen in the section view), for +Z and -Z alike.
    const gp_Ax2 axis = direction.IsParallel(gp_Dir(1.0, 0.0, 0.0), 1e-9)
        ? gp_Ax2(origin, direction)
        : gp_Ax2(origin, direction, gp_Dir(1.0, 0.0, 0.0));
    const gp_Vec xDir(axis.XDirection());
    const gp_Vec yDir(axis.YDirection());
    auto at = [&](double x, double y) { return origin.Translated(xDir * x + yDir * y); };

    const double r = m_diameter / 2.0;
    const double flat = m_width - r;                         // x of the flat
    const double half = std::sqrt(std::max(0.0, r * r - flat * flat));

    try
    {
        const gp_Pnt top = at(flat, half);
        const gp_Pnt bottom = at(flat, -half);
        BRepBuilderAPI_MakeWire wire;
        wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(top, at(-r, 0.0), bottom).Value()).Edge());
        wire.Add(BRepBuilderAPI_MakeEdge(bottom, top).Edge());
        const TopoDS_Face face = BRepBuilderAPI_MakeFace(wire.Wire()).Face();
        TopoDS_Shape shape = BRepPrimAPI_MakePrism(face, gp_Vec(direction) * m_height).Shape();
        if (std::abs(m_rotation) > 1e-9)
        {
            // Turn the flat about the section axis (counter-clockwise seen
            // from +Z).
            gp_Trsf turn;
            const double sign = direction.Z() < 0.0 ? -1.0 : 1.0;
            turn.SetRotation(gp_Ax1(origin, direction), sign * m_rotation * M_PI / 180.0);
            shape = BRepBuilderAPI_Transform(shape, turn, true).Shape();
        }
        shape = qcfSectionEnds::Finish(shape, origin, direction, m_height, r, m_bottom, m_top);
        m_geometry->SetShape(shape);
    }
    catch (const Standard_Failure&)
    {
        // Keep the previous shape.
    }
}

std::vector<qcfSectionParameter> qcfDCylinderSection::OwnParameters() const
{
    std::vector<qcfSectionParameter> parameters = {
        { "diameter", "Diameter D (mm)", m_diameter },
        { "width", "Width across flat W (mm)", m_width },
        { "height", "Height L (mm)", m_height },
        { "rotation", "Rotation about axis (°)", m_rotation, -360.0, 360.0, false },
    };
    qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
    return parameters;
}

bool qcfDCylinderSection::ApplyParameter(const std::string& key, double value)
{
    // The flat cuts the circle: 0 < W < D.
    if (key == "diameter")
    {
        if (value <= m_width) return false;
        m_diameter = value;
        return true;
    }
    if (key == "width")
    {
        if (value >= m_diameter) return false;
        m_width = value;
        return true;
    }
    if (key == "height") { m_height = value; return true; }
    if (key == "rotation") { m_rotation = value; return true; }
    return qcfSectionEnds::Apply(key, value, m_bottom, m_top, m_diameter * 0.45);
}

bool qcfDCylinderSection::SetDiameter(double d)
{
    // Keep the depth of the flat in proportion.
    m_width *= d / m_diameter;
    m_diameter = d;
    CreateShape();
    return true;
}

std::vector<qcfSection::DerivedValue> qcfDCylinderSection::DerivedValues() const
{
    const double r = m_diameter / 2.0;
    const double flat = m_width - r;
    return { { "Flat length (mm)", 2.0 * std::sqrt(std::max(0.0, r * r - flat * flat)), 2 },
             { "Cut depth (mm)", m_diameter - m_width, 2 } };
}

std::string qcfDCylinderSection::DimensionLabel() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "\xC3\x98%g/W%g", std::round(m_diameter * 100.0) / 100.0, std::round(m_width * 100.0) / 100.0);
    return text;
}

std::vector<qcfSectionHandle> qcfDCylinderSection::Handles() const
{
    // Flat on +X: its handle moves the flat. Turned: the diameter.
    if (std::abs(std::remainder(m_rotation, 360.0)) > 1e-9)
        return {
            { "diameter", m_diameter / 2.0, m_height * 0.5, false, false, [s = m_diameter](double o) { return s + 2.0 * o; } },
            { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
        };
    return {
        { "width", m_width - m_diameter / 2.0, m_height * 0.5, false, false, [s = m_width](double o) { return s + o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
