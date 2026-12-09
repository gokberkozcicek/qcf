#pragma once
#include "qcfSection.h"

// A cone from D1 to D2 over the length L, closed by a pointed tip on the
// D2 end. The tip has the included angle α, so its height is
// D2 / 2 / tan(α / 2). The D1 -> D2 transition angle follows from D1, D2
// and L and is read-only.
class qcfTippedConeSection : public qcfSection
{
public:
    qcfTippedConeSection();
    ~qcfTippedConeSection() override;

    void CreateShape() override;
    double Height() const override;
    std::string TypeName() const override { return "Cone with tip"; }
    std::string TypeKey() const override { return "tippedCone"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;
    std::vector<DerivedValue> DerivedValues() const override;

    // Included angle of the D1 -> D2 cone (degrees); 0 when D1 = D2,
    // negative when the cone widens towards D2.
    double TransitionAngle() const;
    double TipHeight() const;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_d1 = 10.15;
    double m_d2 = 9.0;
    double m_length = 1.0;
    double m_tipAngle = 170;  // included angle at the tip, degrees
};
