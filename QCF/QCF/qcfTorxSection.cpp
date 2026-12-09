#define _USE_MATH_DEFINES
#include "qcfTorxSection.h"

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepPrimAPI_MakePrism.hxx>
#include <GC_MakeArcOfCircle.hxx>
#include <Standard_Failure.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
    struct Profile
    {
        // Per lobe k: lobe centre, valley centre, and the tangent points
        // where the lobe starts (from valley k-1) and ends (to valley k).
        double c1 = 0, c2 = 0, re = 0, ri = 0;
        double Angle(int k) const { return k * M_PI / 3.0; }
        void Lobe(int k, double& x, double& y) const { x = c1 * std::cos(Angle(k)); y = c1 * std::sin(Angle(k)); }
        void Valley(int k, double& x, double& y) const
        {
            x = c2 * std::cos(Angle(k) + M_PI / 6.0);
            y = c2 * std::sin(Angle(k) + M_PI / 6.0);
        }
        // Point at distance re from lobe k towards valley v.
        void Touch(int k, int v, double& x, double& y) const
        {
            double lx, ly, vx, vy;
            Lobe(k, lx, ly);
            Valley(v, vx, vy);
            const double d = std::hypot(vx - lx, vy - ly);
            x = lx + (vx - lx) / d * re;
            y = ly + (vy - ly) / d * re;
        }
    };

    bool MakeProfile(double outer, double inner, double lobe, Profile& p)
    {
        p.re = lobe;
        p.ri = qcfTorxSection::InnerArcRadius(outer, inner, lobe);
        p.c1 = outer / 2.0 - lobe;
        p.c2 = inner / 2.0 + p.ri;
        return p.ri > 0.0 && p.c1 > 0.0;
    }

    // Angle of point (x, y) seen from (cx, cy).
    double AngleFrom(double cx, double cy, double x, double y) { return std::atan2(y - cy, x - cx); }
}

double qcfTorxSection::InnerArcRadius(double outer, double inner, double lobe)
{
    // Tangency: |lobe centre - valley centre| = re + ri, the centres 30
    // degrees apart at c1 = A/2 - re and c2 = B/2 + ri.
    const double c1 = outer / 2.0 - lobe;
    const double u = inner / 2.0;
    const double c = std::cos(M_PI / 6.0);
    const double denominator = 2.0 * (u - c1 * c - lobe);
    if (std::abs(denominator) < 1e-12 || inner >= outer)
        return -1.0;
    return (lobe * lobe - c1 * c1 - u * u + 2.0 * c1 * u * c) / denominator;
}

std::vector<std::pair<double, double>> qcfTorxSection::Outline(double outer, double inner, double lobe, int steps)
{
    std::vector<std::pair<double, double>> points;
    Profile p;
    if (!MakeProfile(outer, inner, lobe, p))
        return points;
    for (int k = 0; k < 6; ++k)
    {
        // Lobe arc (convex), counter-clockwise.
        double lx, ly, ax, ay, bx, by;
        p.Lobe(k, lx, ly);
        p.Touch(k, (k + 5) % 6, ax, ay);
        p.Touch(k, k, bx, by);
        double a0 = AngleFrom(lx, ly, ax, ay), a1 = AngleFrom(lx, ly, bx, by);
        while (a1 < a0) a1 += 2.0 * M_PI;
        for (int i = 0; i < steps; ++i)
        {
            const double a = a0 + (a1 - a0) * i / steps;
            points.emplace_back(lx + p.re * std::cos(a), ly + p.re * std::sin(a));
        }
        // Valley arc (concave), clockwise about its centre.
        double vx, vy, cx, cy;
        p.Valley(k, vx, vy);
        p.Touch((k + 1) % 6, k, cx, cy);
        double v0 = AngleFrom(vx, vy, bx, by), v1 = AngleFrom(vx, vy, cx, cy);
        while (v1 > v0) v1 -= 2.0 * M_PI;
        for (int i = 0; i < steps; ++i)
        {
            const double a = v0 + (v1 - v0) * i / steps;
            points.emplace_back(vx + p.ri * std::cos(a), vy + p.ri * std::sin(a));
        }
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
    // Lobes on +-X like the hexagon's corners.
    const gp_Ax2 axis = direction.IsParallel(gp_Dir(1.0, 0.0, 0.0), 1e-9)
        ? gp_Ax2(origin, direction)
        : gp_Ax2(origin, direction, gp_Dir(1.0, 0.0, 0.0));
    const gp_Vec xDir(axis.XDirection());
    const gp_Vec yDir(axis.YDirection());
    auto at = [&](double x, double y) { return origin.Translated(xDir * x + yDir * y); };

    Profile p;
    if (!MakeProfile(m_outer, m_inner, m_lobe, p))
        return;

    try
    {
        // Tangent points first, so neighbouring arcs share them exactly.
        std::vector<gp_Pnt> start(6), end(6);
        for (int k = 0; k < 6; ++k)
        {
            double x, y;
            p.Touch(k, (k + 5) % 6, x, y);
            start[k] = at(x, y);
            p.Touch(k, k, x, y);
            end[k] = at(x, y);
        }

        BRepBuilderAPI_MakeWire wire;
        for (int k = 0; k < 6; ++k)
        {
            // Lobe: through its outermost point.
            const double a = k * M_PI / 3.0;
            const gp_Pnt tip = at((p.c1 + p.re) * std::cos(a), (p.c1 + p.re) * std::sin(a));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(start[k], tip, end[k]).Value()).Edge());
            // Valley: through its innermost point (on B / 2).
            const double b = a + M_PI / 6.0;
            const gp_Pnt bottom = at((p.c2 - p.ri) * std::cos(b), (p.c2 - p.ri) * std::sin(b));
            wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(end[k], bottom, start[(k + 1) % 6]).Value()).Edge());
        }
        if (!wire.IsDone())
            return;

        const TopoDS_Face face = BRepBuilderAPI_MakeFace(wire.Wire()).Face();
        TopoDS_Shape shape = BRepPrimAPI_MakePrism(face, gp_Vec(direction) * m_height).Shape();
        shape = qcfSectionEnds::Finish(shape, origin, direction, m_height, m_outer / 2.0, m_bottom, m_top);
        m_geometry->SetShape(shape);
    }
    catch (const Standard_Failure&)
    {
        // Keep the previous shape.
    }
}

std::vector<qcfSectionParameter> qcfTorxSection::Parameters() const
{
    std::vector<qcfSectionParameter> parameters = {
        { "outerDiameter", "Outer diameter A (mm)", m_outer },
        { "innerDiameter", "Inner diameter B (mm)", m_inner },
        { "lobeRadius", "Lobe radius re (mm)", m_lobe },
        { "height", "Height L (mm)", m_height },
    };
    qcfSectionEnds::AppendParameters(parameters, m_bottom, m_top);
    return parameters;
}

bool qcfTorxSection::ApplyParameter(const std::string& key, double value)
{
    // Every size change must still give a profile.
    auto fits = [](double a, double b, double re)
    {
        Profile p;
        return b < a && MakeProfile(a, b, re, p) && p.c2 - p.ri > 0.0;
    };
    if (key == "outerDiameter")
    {
        if (!fits(value, m_inner, m_lobe)) return false;
        m_outer = value;
        return true;
    }
    if (key == "innerDiameter")
    {
        if (!fits(m_outer, value, m_lobe)) return false;
        m_inner = value;
        return true;
    }
    if (key == "lobeRadius")
    {
        if (!fits(m_outer, m_inner, value)) return false;
        m_lobe = value;
        return true;
    }
    if (key == "height") { m_height = value; return true; }
    return qcfSectionEnds::Apply(key, value, m_bottom, m_top, m_inner * 0.45);
}

bool qcfTorxSection::SetDiameter(double d)
{
    // Scale the whole profile.
    const double s = d / m_outer;
    m_outer = d;
    m_inner *= s;
    m_lobe *= s;
    CreateShape();
    return true;
}

std::vector<qcfSection::DerivedValue> qcfTorxSection::DerivedValues() const
{
    return { { "Valley radius ri (mm)", InnerArcRadius(m_outer, m_inner, m_lobe), 3 } };
}

std::string qcfTorxSection::DimensionLabel() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "A%g/B%g", std::round(m_outer * 100.0) / 100.0, std::round(m_inner * 100.0) / 100.0);
    return text;
}

std::vector<qcfSectionHandle> qcfTorxSection::Handles() const
{
    return {
        { "outerDiameter", m_outer / 2.0, m_height * 0.5, false, false, [s = m_outer](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
