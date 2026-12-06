#include "qcfHexagonSection.h"

#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakePrism.hxx>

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
    const gp_Ax2 axis(origin, direction);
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

    m_geometry->SetShape(hexagonShape);
}

std::vector<qcfSectionParameter> qcfHexagonSection::Parameters() const
{
    return {
        { "sw", "Width across flats SW", m_sw },
        { "height", "Height L", m_height },
    };
}

bool qcfHexagonSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "sw") { m_sw = value; return true; }
    if (key == "height") { m_height = value; return true; }
    return false;
}
