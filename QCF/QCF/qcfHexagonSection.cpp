#define _USE_MATH_DEFINES
#include <cmath>
#include <algorithm>
#include "qcfHexagonSection.h"

#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <Standard_Failure.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>

#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Vec.hxx>

#include <cmath>

qcfHexagonSection::qcfHexagonSection()
{
    CreateShape();
}

qcfHexagonSection::qcfHexagonSection(double sw)
{
    m_sw = sw;
    CreateShape();
}

qcfHexagonSection::~qcfHexagonSection()
{
}

void qcfHexagonSection::CreateShape()
{
    const gp_Pnt origin(
        m_position.X(),
        m_position.Y(),
        m_position.Z()
    );

    // Local frame of the section: the hexagon lies in the plane normal
    // to the section direction and is extruded along that direction.
    const gp_Dir direction = m_geometry->Direction();
    // Corners on +-X, flats facing +-Y, for +Z and -Z alike.
    const gp_Ax2 axis = direction.IsParallel(gp_Dir(1.0, 0.0, 0.0), 1e-9)
        ? gp_Ax2(origin, direction)
        : gp_Ax2(origin, direction, gp_Dir(1.0, 0.0, 0.0));
    const gp_Vec xDir(axis.XDirection());
    const gp_Vec yDir(axis.YDirection());

    // m_sw is the width across flats (SW). For a regular hexagon the
    // circumradius (= side length) is SW / sqrt(3).
    const double radius = m_sw / std::sqrt(3.0);

    BRepBuilderAPI_MakePolygon polygon;

    // Create 6 vertices around the center.
    for (int i = 0; i < 6; ++i)
    {
        const double angle =
            i * M_PI / 3.0;

        const gp_Pnt point = origin.Translated(
            xDir * (radius * std::cos(angle)) +
            yDir * (radius * std::sin(angle))
        );

        polygon.Add(point);
    }

    polygon.Close();

    TopoDS_Wire wire = polygon.Wire();

    // Create hexagonal face
    BRepBuilderAPI_MakeFace faceMaker(wire);
    TopoDS_Face face = faceMaker.Face();

    // Extrude along the section direction
    const gp_Vec extrusion = gp_Vec(direction) * m_height;

    BRepPrimAPI_MakePrism prism(face, extrusion);

    TopoDS_Shape hexagonShape = prism.Shape();

    if (m_edgeRadius > 0.0)
    {
        // Round the six edges that run along the section direction.
        try
        {
            BRepFilletAPI_MakeFillet fillet(hexagonShape);
            TopTools_IndexedMapOfShape edges;
            TopExp::MapShapes(hexagonShape, TopAbs_EDGE, edges);
            for (int i = 1; i <= edges.Extent(); ++i)
            {
                const TopoDS_Edge& edge = TopoDS::Edge(edges(i));
                BRepAdaptor_Curve curve(edge);
                if (curve.GetType() != GeomAbs_Line)
                    continue;
                if (curve.Line().Direction().IsParallel(direction, 1e-6))
                    fillet.Add(m_edgeRadius, edge);
            }
            fillet.Build();
            if (fillet.IsDone())
                hexagonShape = fillet.Shape();
        }
        catch (const Standard_Failure&)
        {
            // Keep the sharp prism.
        }
    }

    // Taper and fillet of the end faces.
    hexagonShape = qcfSectionEnds::Finish(hexagonShape, origin, direction, m_height, radius, m_bottom, m_top);

    hexagonShape = RotateAboutAxis(hexagonShape, origin, direction, m_rotation);
    m_geometry->SetShape(hexagonShape);
}

std::vector<qcfSectionParameter> qcfHexagonSection::OwnParameters() const
{
    std::vector<qcfSectionParameter> parameters = {
        { "sw", "Width across flats SW (mm)", m_sw },
        { "height", "Height L (mm)", m_height },
        RotationParameter(m_rotation),
        { "edgeRadius", "Edge radius R (mm)", m_edgeRadius, 0.0 },
    };
    qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
    return parameters;
}

bool qcfHexagonSection::ApplyParameter(const std::string& key, double value)
{
    // The fillets of two neighbouring corners meet at R = SW / 2.
    if (key == "sw")
    {
        if (m_edgeRadius > 0.0 && value <= 2.0 * m_edgeRadius)
            return false;
        m_sw = value;
        return true;
    }
    if (key == "edgeRadius")
    {
        if (value >= m_sw / 2.0)
            return false;
        m_edgeRadius = value;
        return true;
    }
    if (key == "height") { m_height = value; return true; }
    if (key == "rotation") { m_rotation = value; return true; }
    // Nut chamfer: starts a little inside the flats.
    return qcfSectionEnds::Apply(key, value, m_bottom, m_top, m_sw * 0.45);
}

// Across flats: the hexagon sits inside the round section before it.
double qcfHexagonSection::StartDiameter() const { return m_sw; }
double qcfHexagonSection::EndDiameter() const { return m_sw; }
bool qcfHexagonSection::SetDiameter(double d) { return SetParameter("sw", d); }

std::vector<qcfSectionHandle> qcfHexagonSection::Handles() const
{
    return {
        { "sw", m_sw / std::sqrt(3.0), m_height * 0.5, false, false, [s = m_sw](double o) { return s + std::sqrt(3.0) * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
