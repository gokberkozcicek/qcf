#pragma once

#include <cmath>

class qcfPoint3D
{
public:
    // Constructors
    qcfPoint3D() : m_x(0.0), m_y(0.0), m_z(0.0) {}
    qcfPoint3D(double x, double y, double z) : m_x(x), m_y(y), m_z(z) {}

    // Getters & Setters
    double X() const { return m_x; }
    double Y() const { return m_y; }
    double Z() const { return m_z; }

    void SetX(double x) { m_x = x; }
    void SetY(double y) { m_y = y; }
    void SetZ(double z) { m_z = z; }

    void Set(double x, double y, double z)
    {
        m_x = x;
        m_y = y;
        m_z = z;
    }

    // Mathematical Operations
    double DistanceTo(const qcfPoint3D& other) const
    {
        double dx = m_x - other.m_x;
        double dy = m_y - other.m_y;
        double dz = m_z - other.m_z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    // Operator Overloading
    bool operator==(const qcfPoint3D& other) const
    {
        constexpr double epsilon = 1e-9;
        return std::abs(m_x - other.m_x) < epsilon &&
            std::abs(m_y - other.m_y) < epsilon &&
            std::abs(m_z - other.m_z) < epsilon;
    }

    bool operator!=(const qcfPoint3D& other) const
    {
        return !(*this == other);
    }

    qcfPoint3D operator+(const qcfPoint3D& other) const
    {
        return qcfPoint3D(m_x + other.m_x, m_y + other.m_y, m_z + other.m_z);
    }

    qcfPoint3D operator-(const qcfPoint3D& other) const
    {
        return qcfPoint3D(m_x - other.m_x, m_y - other.m_y, m_z - other.m_z);
    }

    qcfPoint3D operator*(double scalar) const
    {
        return qcfPoint3D(m_x * scalar, m_y * scalar, m_z * scalar);
    }

private:
    double m_x{ 0.0 };
    double m_y{ 0.0 };
    double m_z{ 0.0 };
};