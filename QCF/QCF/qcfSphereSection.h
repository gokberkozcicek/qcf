#pragma once
#include "qcfSection.h"

// Spherical segment (dome): the part of a sphere of diameter SD cut by a
// plane, height H along the section direction (H = SD is a whole ball).
// The flat face is at the start, or at the end with "Dome at start".
class qcfSphereSection : public qcfSection
{
public:
    qcfSphereSection();
    ~qcfSphereSection() override = default;

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Sphere"; }
    std::string TypeKey() const override { return "sphere"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<DerivedValue> DerivedValues() const override;
    std::vector<qcfSectionHandle> Handles() const override;
    double SideHalfWidth() const override;
    std::string DimensionLabel() const override;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    // Diameter of the cut at the flat face.
    double FlatDiameter() const;
    // Height of the sphere centre above the start.
    double CenterHeight() const;

    double m_sphereDiameter = 12.0;
    double m_height = 6.0;
    bool m_domeAtStart = false;
};
