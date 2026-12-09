#define _USE_MATH_DEFINES
#include "qcfSphereSection.h"

#include <BRepPrimAPI_MakeSphere.hxx>
#include <Standard_Failure.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <cstdio>

qcfSphereSection::qcfSphereSection()
{
    CreateShape();
}

double qcfSphereSection::FlatDiameter() const
{
    const double r = m_sphereDiameter / 2.0;
    const double h = std::min(m_height, m_sphereDiameter);
    return 2.0 * std::sqrt(std::max(0.0, h * (2.0 * r - h)));
}

double qcfSphereSection::CenterHeight() const
{
    const double r = m_sphereDiameter / 2.0;
    return m_domeAtStart ? r : m_height - r;
}

void qcfSphereSection::CreateShape()
{
    const gp_Pnt origin(m_position.X(), m_position.Y(), m_position.Z());
    const gp_Dir direction = m_geometry->Direction();
    const double r = m_sphereDiameter / 2.0;

    const double c = CenterHeight();
    const gp_Pnt center = origin.Translated(gp_Vec(direction) * c);
    const gp_Ax2 axis(center, direction);

    // A whole ball needs no cut.
    if (m_height >= m_sphereDiameter - 1e-9)
    {
        m_geometry->SetShape(BRepPrimAPI_MakeSphere(axis, r).Shape());
        return;
    }

    // The band of the sphere between two latitudes: from the flat face
    // (start or end) to the pole on the dome side. No boolean cut, so no
    // trouble with the pole touching a cutting plane.
    const double flat = m_domeAtStart ? m_height - c : -c;   // flat face, from the centre
    const double latitude = std::asin(std::clamp(flat / r, -1.0, 1.0));
    const double low = m_domeAtStart ? -M_PI / 2.0 : latitude;
    const double high = m_domeAtStart ? latitude : M_PI / 2.0;
    m_geometry->SetShape(BRepPrimAPI_MakeSphere(axis, r, low, high).Shape());
}

std::vector<qcfSectionParameter> qcfSphereSection::OwnParameters() const
{
    qcfSectionParameter domeAtStart{ "domeAtStart", "Dome at start", m_domeAtStart ? 1.0 : 0.0, 0.0, 1.0, false };
    domeAtStart.isBool = true;
    return {
        { "sphereDiameter", "Sphere diameter SD (mm)", m_sphereDiameter },
        { "height", "Height H (mm)", m_height },
        domeAtStart,
    };
}

bool qcfSphereSection::ApplyParameter(const std::string& key, double value)
{
    if (key == "sphereDiameter")
    {
        // The segment cannot be higher than the ball.
        if (value < m_height - 1e-9)
            return false;
        m_sphereDiameter = value;
        return true;
    }
    if (key == "height")
    {
        if (value > m_sphereDiameter + 1e-9)
            return false;
        m_height = std::min(value, m_sphereDiameter);
        return true;
    }
    if (key == "domeAtStart")
    {
        m_domeAtStart = value > 0.5;
        return true;
    }
    return false;
}

double qcfSphereSection::StartDiameter() const { return m_domeAtStart ? 0.0 : FlatDiameter(); }
double qcfSphereSection::EndDiameter() const { return m_domeAtStart ? FlatDiameter() : 0.0; }

bool qcfSphereSection::SetDiameter(double d)
{
    // The sphere through a flat face of diameter d at the current height.
    const double h = m_height;
    const double r = (d * d / 4.0 + h * h) / (2.0 * h);
    m_sphereDiameter = 2.0 * r;
    CreateShape();
    return true;
}

std::vector<qcfSection::DerivedValue> qcfSphereSection::DerivedValues() const
{
    return { { "Flat face diameter (mm)", FlatDiameter(), 2 },
             { "Sphere radius SR (mm)", m_sphereDiameter / 2.0, 2 } };
}

double qcfSphereSection::SideHalfWidth() const
{
    // The equator if it lies inside the segment, else the flat face.
    const double c = CenterHeight();
    if (c >= -1e-9 && c <= m_height + 1e-9)
        return m_sphereDiameter / 2.0;
    return FlatDiameter() / 2.0;
}

std::string qcfSphereSection::DimensionLabel() const
{
    char text[64];
    std::snprintf(text, sizeof(text), "SR%g", std::round(m_sphereDiameter / 2.0 * 100.0) / 100.0);
    return text;
}

std::vector<qcfSectionHandle> qcfSphereSection::Handles() const
{
    const double z = std::clamp(CenterHeight(), 0.0, m_height);
    return {
        { "sphereDiameter", SideHalfWidth(), z, false, false, [s = m_sphereDiameter](double o) { return s + 2.0 * o; } },
        { "height", 0.0, m_height, true, false, [s = m_height](double o) { return s + o; } },
    };
}
