#include "qcfHexagonSection.h"

#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepPrimAPI_MakePrism.hxx>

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
    const double x = m_position.X();
    const double y = m_position.Y();
    const double z = m_position.Z();

    // For a regular hexagon, circumradius = side length.
    const double radius = m_sw;

    BRepBuilderAPI_MakePolygon polygon;

    // Create 6 vertices around the center.
    for (int i = 0; i < 6; ++i)
    {
        const double angle =
            i * M_PI / 3.0;

        gp_Pnt point(
            x + radius * std::cos(angle),
            y + radius * std::sin(angle),
            z
        );

        polygon.Add(point);
    }

    polygon.Close();

    TopoDS_Wire wire = polygon.Wire();

    // Create hexagonal face
    BRepBuilderAPI_MakeFace faceMaker(wire);
    TopoDS_Face face = faceMaker.Face();

    // Extrude along Z
    gp_Vec extrusion(
        0.0,
        0.0,
        m_height
    );

    BRepPrimAPI_MakePrism prism(face, extrusion);

    TopoDS_Shape hexagonShape = prism.Shape();

    m_geometry->SetShape(hexagonShape);
}
