#pragma once
#include "qcfSectionEnds.h"
#include "qcfSection.h"

#include <vector>

// Torx as a double hexagon: a 12-point star with sharp corners, points
// on the outer diameter A and valleys on the inner diameter B, extruded
// for the height. With B = A cos30 / cos15 it is exactly two hexagons
// turned 30 degrees to each other.
class qcfTorxSection : public qcfSection
{
public:
    qcfTorxSection();
    ~qcfTorxSection() override = default;

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Torx"; }
    std::string TypeKey() const override { return "torx"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override { return m_outer; }
    double EndDiameter() const override { return m_outer; }
    bool SetDiameter(double d) override;
    std::vector<DerivedValue> DerivedValues() const override;
    std::vector<qcfSectionHandle> Handles() const override;
    std::string DimensionLabel() const override;
    double SideHalfWidth() const override;

    // Inner diameter of two overlapping hexagons with points on outer.
    static double DoubleHexagonInner(double outer);
    // The 24 corners (x, y), points on +-X; for the shape and the icon.
    static std::vector<std::pair<double, double>> Outline(double outer, double inner);

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_outer = 12.0;                       // A
    double m_inner = DoubleHexagonInner(12.0);   // B
    double m_height = 5.0;
    double m_rotation = 0.0;   // degrees about the axis
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
