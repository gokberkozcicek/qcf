#pragma once
#include "qcfSectionEnds.h"
#include "qcfSection.h"

// D-cut (half moon) cylinder: a cylinder of diameter D with a flat on the
// +X side, W across the flat (from the flat to the opposite side), turned
// about its axis by the rotation angle.
class qcfDCylinderSection : public qcfSection
{
public:
    qcfDCylinderSection();
    ~qcfDCylinderSection() override = default;

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "D-cut cylinder"; }
    std::string TypeKey() const override { return "dCylinder"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override { return m_diameter; }
    double EndDiameter() const override { return m_diameter; }
    bool SetDiameter(double d) override;
    std::vector<DerivedValue> DerivedValues() const override;
    std::vector<qcfSectionHandle> Handles() const override;
    std::string DimensionLabel() const override;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_diameter = 12.0;  // D
    double m_width = 9.0;      // W, across the flat
    double m_height = 5.0;
    double m_rotation = 0.0;   // degrees about the axis; 0 = flat on +X
    qcfSectionEnd m_bottom;
    qcfSectionEnd m_top;
};
