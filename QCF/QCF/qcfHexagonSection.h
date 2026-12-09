#pragma once
#include <cmath>
#include "qcfSectionEnds.h"
#include "qcfSection.h"

class qcfHexagonSection : public qcfSection
{
public:
    qcfHexagonSection();
    qcfHexagonSection(double sw);
    ~qcfHexagonSection();

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Hexagonal prism"; }
    std::string TypeKey() const override { return "hexagon"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;
    // Corners on +-X: across corners in the cut and from above.
    double SideHalfWidth() const override { return m_sw / std::sqrt(3.0); }

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_sw = 12;
    double m_height = 5;
    // Fillet radius of the six vertical edges; 0 = sharp. Below SW / 2.
    double m_edgeRadius = 0;
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
