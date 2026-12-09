#pragma once
#include "qcfSection.h"

// Cone that ends in a sharp tip, given by its base diameter and its
// included (apex) angle. The base sits at the section position, the tip
// points along the section direction; the height follows from both:
// H = R / tan(angle / 2).
class qcfPointedConeSection : public qcfSection
{
public:
    qcfPointedConeSection();
    ~qcfPointedConeSection() override;

    void CreateShape() override;
    double Height() const override;
    std::string TypeName() const override { return "Pointed cone"; }
    std::string TypeKey() const override { return "pointedCone"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_baseRadius = 5;
    double m_angle = 90;   // included angle at the tip, degrees
};
