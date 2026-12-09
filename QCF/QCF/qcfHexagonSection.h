#pragma once
#include <cmath>
#include <algorithm>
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
    double SideHalfWidth() const override
    {
        // Farthest corner from the axis along X.
        double x = 0.0;
        for (int k = 0; k < 6; ++k)
            x = std::max(x, std::abs(std::cos((m_rotation + 60.0 * k) * 3.14159265358979323846 / 180.0)));
        return m_sw / std::sqrt(3.0) * x;
    }

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_sw = 12;
    double m_height = 5;
    double m_rotation = 0.0;   // degrees about the axis
    // Fillet radius of the six vertical edges; 0 = sharp. Below SW / 2.
    double m_edgeRadius = 0;
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
