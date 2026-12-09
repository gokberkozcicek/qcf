#include "qcfRectangleSection.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Standard_Failure.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstdio>

qcfRectangleSection::qcfRectangleSection()
{
    CreateShape();
}

void qcfRectangleSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Dir direction = m_geometry->Direction();
    // Width along X, depth along Y, for +Z and -Z alike.
    const gp_Ax2 frame = direction.IsParallel(gp_Dir(1.0, 0.0, 0.0), 1e-9)
        ? gp_Ax2(origin, direction)
        : gp_Ax2(origin, direction, gp_Dir(1.0, 0.0, 0.0));
    const gp_Vec xDir(frame.XDirection());
    const gp_Vec yDir(frame.YDirection());

    const gp_Pnt corner = origin.Translated(xDir * (-m_width / 2.0) + yDir * (-m_depth / 2.0));
    TopoDS_Shape shape = BRepPrimAPI_MakeBox(gp_Ax2(corner, direction, frame.XDirection()),
                                             m_width, m_depth, m_height).Shape();

    if (m_edgeRadius > 0.0)
    {
        // Round the four edges along the section direction.
        try
        {
            BRepFilletAPI_MakeFillet fillet(shape);
            TopTools_IndexedMapOfShape edges;
            TopExp::MapShapes(shape, TopAbs_EDGE, edges);
            for (int i = 1; i <= edges.Extent(); ++i)
            {
                const TopoDS_Edge& edge = TopoDS::Edge(edges(i));
                BRepAdaptor_Curve curve(edge);
                if (curve.GetType() == GeomAbs_Line && curve.Line().Direction().IsParallel(direction, 1e-6))
                    fillet.Add(m_edgeRadius, edge);
            }
            fillet.Build();
            if (fillet.IsDone())
                shape = fillet.Shape();
        }
        catch (const Standard_Failure&)
        {
            // Keep the sharp edges.
        }
    }

    shape = qcfSectionEnds::Finish(shape, origin, direction, m_height, PlanRadius(), m_bottom, m_top);
    shape = RotateAboutAxis(shape, origin, direction, m_rotation);
    m_geometry->SetShape(shape);
}

std::vector<qcfSectionParameter> qcfRectangleSection::OwnParameters() const
{
    std::vector<qcfSectionParameter> parameters = {
        { "width", "Width W (mm)", m_width },
        { "depth", "Depth D (mm)", m_depth },
        { "height", "Height L (mm)", m_height },
        RotationParameter(m_rotation),
        { "edgeRadius", "Edge radius R (mm)", m_edgeRadius, 0.0 },
    };
    qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
    return parameters;
}

bool qcfRectangleSection::ApplyParameter(const std::string& key, double value)
{
    // The edge radius must stay below half the shorter side.
    if (key == "width")
    {
        if (m_edgeRadius > 0.0 && value <= 2.0 * m_edgeRadius) return false;
        m_width = value;
        return true;
    }
    if (key == "depth")
    {
        if (m_edgeRadius > 0.0 && value <= 2.0 * m_edgeRadius) return false;
        m_depth = value;
        return true;
    }
    if (key == "edgeRadius")
    {
        if (value >= std::min(m_width, m_depth) / 2.0) return false;
        m_edgeRadius = value;
        return true;
    }
    if (key == "height") { m_height = value; return true; }
    if (key == "rotation") { m_rotation = value; return true; }
    return qcfSectionEnds::Apply(key, value, m_bottom, m_top, std::min(m_width, m_depth) * 0.45);
}

bool qcfRectangleSection::SetDiameter(double d)
{
    // A square that fits the diameter.
    m_width = d;
    m_depth = d;
    m_edgeRadius = std::min(m_edgeRadius, d / 2.0 * 0.9);
    CreateShape();
    return true;
}

double qcfRectangleSection::SideHalfWidth() const
{
    const double a = m_rotation * 3.14159265358979323846 / 180.0;
    return m_width / 2.0 * std::abs(std::cos(a)) + m_depth / 2.0 * std::abs(std::sin(a));
}

double qcfRectangleSection::PlanRadius() const
{
    return std::hypot(m_width, m_depth) / 2.0;
}

std::string qcfRectangleSection::DimensionLabel() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "%gx%g", std::round(m_width * 100.0) / 100.0, std::round(m_depth * 100.0) / 100.0);
    return text;
}

std::vector<qcfSectionHandle> qcfRectangleSection::Handles() const
{
    return {
        { "width", m_width / 2.0, m_height * 0.5, false, false, [s = m_width](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
