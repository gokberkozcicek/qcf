#define _USE_MATH_DEFINES
#include "qcfSectionEnds.h"

#include <BRepAdaptor_Curve.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>
#include <BRepFilletAPI_MakeFillet.hxx>
#include <BRepPrimAPI_MakeRevol.hxx>
#include <Standard_Failure.hxx>
#include <TopExp.hxx>
#include <TopTools_IndexedMapOfShape.hxx>
#include <TopoDS.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Vec.hxx>

#include <algorithm>
#include <cmath>

namespace
{
    void Append(std::vector<qcfSectionParameter>& parameters, const qcfSectionEnd& end,
                const std::string& prefix, const std::string& group)
    {
        qcfSectionParameter taper{ prefix + "Taper", "Taper", end.taper ? 1.0 : 0.0, 0.0, 1.0, false };
        taper.group = group;
        taper.isBool = true;
        parameters.push_back(taper);
        if (end.taper)
        {
            qcfSectionParameter angle{ prefix + "TaperAngle", "Taper angle from face (°)", end.taperAngle, 1.0, 89.0, false };
            angle.group = group;
            parameters.push_back(angle);
            qcfSectionParameter diameter{ prefix + "BaseDiameter", "Base diameter (mm)", end.baseRadius * 2.0 };
            diameter.group = group;
            parameters.push_back(diameter);
        }

        qcfSectionParameter fillet{ prefix + "Fillet", "Fillet", end.fillet ? 1.0 : 0.0, 0.0, 1.0, false };
        fillet.group = group;
        fillet.isBool = true;
        parameters.push_back(fillet);
        if (end.fillet)
        {
            qcfSectionParameter radius{ prefix + "FilletRadius", "Fillet radius (mm)", end.filletRadius };
            radius.group = group;
            parameters.push_back(radius);
        }
    }

    bool ApplyEnd(const std::string& key, double value, qcfSectionEnd& end, const std::string& prefix,
                  double defaultBaseRadius)
    {
        if (key.rfind(prefix, 0) != 0)
            return false;
        const std::string name = key.substr(prefix.size());
        if (name == "Taper")
        {
            end.taper = value > 0.5;
            if (end.taper && end.baseRadius <= 0.0)
                end.baseRadius = defaultBaseRadius;
            return true;
        }
        if (name == "TaperAngle") { end.taperAngle = value; return true; }
        if (name == "BaseDiameter") { end.baseRadius = value / 2.0; return true; }
        if (name == "Fillet") { end.fillet = value > 0.5; return true; }
        if (name == "FilletRadius") { end.filletRadius = value; return true; }
        return false;
    }

    gp_Pnt At(const gp_Pnt& origin, const gp_Dir& direction, const gp_Dir& radial, double r, double z)
    {
        return origin.Translated(gp_Vec(radial) * r + gp_Vec(direction) * z);
    }

    // Keeps the part of shape inside the taper cone of the end face at
    // z = face (along direction); inward is +1 when the section lies at
    // larger z than the face, else -1.
    TopoDS_Shape Taper(const TopoDS_Shape& shape, const gp_Pnt& origin, const gp_Dir& direction,
                       double height, double outerRadius, double face, double inward,
                       const qcfSectionEnd& end)
    {
        const double r0 = end.baseRadius;
        if (r0 <= 0.0 || r0 >= outerRadius)
            return shape;

        const double slope = std::tan(end.taperAngle * M_PI / 180.0); // axial per radial
        const double r2 = outerRadius * 1.2 + 0.1;
        const double h = (r2 - r0) * slope;
        const double length = height + h + 1.0;
        // Start a little outside the face so no face of the cone lies on
        // the end face (coplanar faces trouble the boolean).
        const double e = std::min(1.0, r0 * slope * 0.5);

        // Any direction normal to the axis: the profile is revolved.
        const gp_Dir radial = gp_Ax2(origin, direction).XDirection();
        BRepBuilderAPI_MakePolygon polygon;
        polygon.Add(At(origin, direction, radial, 0.0, face - inward * e));
        polygon.Add(At(origin, direction, radial, r0 - e / slope, face - inward * e));
        polygon.Add(At(origin, direction, radial, r2, face + inward * h));
        polygon.Add(At(origin, direction, radial, r2, face + inward * length));
        polygon.Add(At(origin, direction, radial, 0.0, face + inward * length));
        polygon.Close();

        const TopoDS_Face profile = BRepBuilderAPI_MakeFace(polygon.Wire()).Face();
        BRepPrimAPI_MakeRevol keep(profile, gp_Ax1(origin, direction), 2.0 * M_PI);
        BRepAlgoAPI_Common common(shape, keep.Shape());
        if (!common.IsDone() || common.Shape().IsNull())
            return shape;
        return common.Shape();
    }

    // Edges lying in the end face plane z = face.
    void AddFaceEdges(BRepFilletAPI_MakeFillet& fillet, const TopoDS_Shape& shape, const gp_Pnt& origin,
                      const gp_Dir& direction, double face, double radius, double tolerance)
    {
        TopTools_IndexedMapOfShape edges;
        TopExp::MapShapes(shape, TopAbs_EDGE, edges);
        for (int i = 1; i <= edges.Extent(); ++i)
        {
            const TopoDS_Edge& edge = TopoDS::Edge(edges(i));
            BRepAdaptor_Curve curve(edge);
            bool inPlane = true;
            for (double t : { 0.0, 0.37, 0.71, 1.0 })
            {
                const double u = curve.FirstParameter() + (curve.LastParameter() - curve.FirstParameter()) * t;
                const gp_Vec offset(origin, curve.Value(u));
                inPlane = inPlane && std::abs(offset.Dot(gp_Vec(direction)) - face) < tolerance;
            }
            if (inPlane)
                fillet.Add(radius, edge);
        }
    }
}

void qcfSectionEnds::AppendParameters(std::vector<qcfSectionParameter>& parameters,
                                      const qcfSectionEnd& bottom, const qcfSectionEnd& top)
{
    // Top first: the property grid lists the groups top to bottom.
    Append(parameters, top, "top", "Top end");
    Append(parameters, bottom, "bottom", "Bottom end");
}

bool qcfSectionEnds::Apply(const std::string& key, double value, qcfSectionEnd& bottom, qcfSectionEnd& top,
                           double defaultBaseRadius)
{
    return ApplyEnd(key, value, bottom, "bottom", defaultBaseRadius) ||
           ApplyEnd(key, value, top, "top", defaultBaseRadius);
}

TopoDS_Shape qcfSectionEnds::Finish(const TopoDS_Shape& shape, const gp_Pnt& origin, const gp_Dir& direction,
                                    double height, double outerRadius,
                                    const qcfSectionEnd& bottom, const qcfSectionEnd& top)
{
    if (shape.IsNull())
        return shape;

    // The start face (z = 0 along direction) is the bottom unless the
    // section points down (a punch).
    const bool down = direction.Z() < 0.0;
    const qcfSectionEnd& start = down ? top : bottom;
    const qcfSectionEnd& end = down ? bottom : top;

    TopoDS_Shape result = shape;
    try
    {
        if (start.taper)
            result = Taper(result, origin, direction, height, outerRadius, 0.0, 1.0, start);
        if (end.taper)
            result = Taper(result, origin, direction, height, outerRadius, height, -1.0, end);
    }
    catch (const Standard_Failure&)
    {
        result = shape;
    }

    if (start.fillet || end.fillet)
    {
        try
        {
            const double tolerance = std::max(1e-5, height * 1e-6);
            BRepFilletAPI_MakeFillet fillet(result);
            if (start.fillet)
                AddFaceEdges(fillet, result, origin, direction, 0.0, start.filletRadius, tolerance);
            if (end.fillet)
                AddFaceEdges(fillet, result, origin, direction, height, end.filletRadius, tolerance);
            fillet.Build();
            if (fillet.IsDone() && !fillet.Shape().IsNull())
                result = fillet.Shape();
        }
        catch (const Standard_Failure&)
        {
            // Keep the shape without the fillet.
        }
    }
    return result;
}
