#pragma once
#include "qcfSectionEnds.h"
#include "qcfSection.h"

#include <vector>

class gp_Pnt2d;

// Hexalobular (Torx) prism: six round lobes of radius re on the outer
// diameter A, joined by concave arcs of radius ri touching the inner
// diameter B, extruded for the height.
class qcfTorxSection : public qcfSection
{
public:
    qcfTorxSection();
    ~qcfTorxSection() override = default;

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Torx"; }
    std::string TypeKey() const override { return "torx"; }
    std::vector<qcfSectionParameter> Parameters() const override;
    double StartDiameter() const override { return m_outer; }
    double EndDiameter() const override { return m_outer; }
    bool SetDiameter(double d) override;
    std::vector<DerivedValue> DerivedValues() const override;
    std::vector<qcfSectionHandle> Handles() const override;
    std::string DimensionLabel() const override;

    // The concave radius ri for outer A, inner B and lobe radius re, so
    // that the arcs meet tangentially; <= 0 if no profile fits.
    static double InnerArcRadius(double outer, double inner, double lobe);
    // Outline points (x, y), arcs sampled with steps points each; for the
    // tree icon.
    static std::vector<std::pair<double, double>> Outline(double outer, double inner, double lobe, int steps);

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_outer = 12.0;   // A
    double m_inner = 8.6;    // B
    double m_lobe = 0.9;     // re
    double m_height = 5.0;
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
