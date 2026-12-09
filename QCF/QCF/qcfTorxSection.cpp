#define _USE_MATH_DEFINES
#include "qcfTorxSection.h"

#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <Standard_Failure.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstdio>

double qcfTorxSection::DoubleHexagonInner(double outer)
{
    // Where the sides of the two hexagons cross.
    return outer * std::cos(M_PI / 6.0) / std::cos(M_PI / 12.0);
}

std::vector<std::pair<double, double>> qcfTorxSection::Outline(double outer, double inner)
{
    std::vector<std::pair<double, double>> points;
    for (int k = 0; k < 12; ++k)
    {
        const double a = k * M_PI / 6.0;           // point
        const double b = a + M_PI / 12.0;          // valley
        points.emplace_back(outer / 2.0 * std::cos(a), outer / 2.0 * std::sin(a));
        points.emplace_back(inner / 2.0 * std::cos(b), inner / 2.0 * std::sin(b));
    }
    return points;
}

qcfTorxSection::qcfTorxSection()
{
    CreateShape();
}

void qcfTorxSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Dir direction = m_geometry->Direction();
    // Points on +-X like the hexagon's corners.
    const gp_Ax2 axis = direction.IsParallel(gp_Dir(1.0, 0.0, 0.0), 1e-9)
        ? gp_Ax2(origin, direction)
        : gp_Ax2(origin, direction, gp_Dir(1.0, 0.0, 0.0));
    const gp_Vec xDir(axis.XDirection());
    const gp_Vec yDir(axis.YDirection());

    try
    {
        BRepBuilderAPI_MakePolygon polygon;
        for (const auto& point : Outline(m_outer, m_inner))
            polygon.Add(origin.Translated(xDir * point.first + yDir * point.second));
        polygon.Close();

        const TopoDS_Face face = BRepBuilderAPI_MakeFace(polygon.Wire()).Face();
        TopoDS_Shape shape = BRepPrimAPI_MakePrism(face, gp_Vec(direction) * m_height).Shape();
        shape = qcfSectionEnds::Finish(shape, origin, direction, m_height, m_outer / 2.0, m_bottom, m_top);
    shape = RotateAboutAxis(shape, origin, direction, m_rotation);
        m_geometry->SetShape(shape);
    }
    catch (const Standard_Failure&)
    {
        // Keep the previous shape.
    }
}

std::vector<qcfSectionParameter> qcfTorxSection::OwnParameters() const
{
    std::vector<qcfSectionParameter> parameters = {
        { "outerDiameter", "Outer diameter A (mm)", m_outer },
        { "innerDiameter", "Inner diameter B (mm)", m_inner },
        { "height", "Height L (mm)", m_height },
        RotationParameter(m_rotation),
    };
    qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
    return parameters;
}

bool qcfTorxSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "outerDiameter")
    {
        if (value <= m_inner) return false;
        m_outer = value;
        return true;
    }
    if (key == "innerDiameter")
    {
        if (value >= m_outer) return false;
        m_inner = value;
        return true;
    }
    if (key == "height") { m_height = value; return true; }
    if (key == "rotation") { m_rotation = value; return true; }
    return qcfSectionEnds::Apply(key, value, m_bottom, m_top, m_inner * 0.45);
}

bool qcfTorxSection::SetDiameter(double d)
{
    // Scale the whole profile.
    m_inner *= d / m_outer;
    m_outer = d;
    CreateShape();
    return true;
}

std::vector<qcfSection::DerivedValue> qcfTorxSection::DerivedValues() const
{
    return { { "B of an exact double hexagon (mm)", DoubleHexagonInner(m_outer), 3 } };
}

double qcfTorxSection::SideHalfWidth() const
{
    // Farthest point from the axis along X.
    double x = 0.0;
    for (const auto& point : Outline(m_outer, m_inner))
    {
        const double a = m_rotation * M_PI / 180.0;
        x = std::max(x, std::abs(point.first * std::cos(a) - point.second * std::sin(a)));
    }
    return x;
}

std::string qcfTorxSection::DimensionLabel() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "A%g/B%g", std::round(m_outer * 100.0) / 100.0, std::round(m_inner * 100.0) / 100.0);
    return text;
}

std::vector<qcfSectionHandle> qcfTorxSection::Handles() const
{
    // Outer diameter A and height; B from the property grid.
    return {
        { "outerDiameter", m_outer / 2.0, m_height * 0.5, false, false, [s = m_outer](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
