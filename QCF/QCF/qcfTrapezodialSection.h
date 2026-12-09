#pragma once
#include "qcfSection.h"

class qcfTrapezodialSection : public qcfSection
{
public:
    qcfTrapezodialSection();
    qcfTrapezodialSection(double d1, double d2, double height);
    ~qcfTrapezodialSection();

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Truncated cone"; }
    std::string TypeKey() const override { return "cone"; }
    std::vector<qcfSectionParameter> OwnParameters() const override;
    double StartDiameter() const override;
    double EndDiameter() const override;
    bool SetDiameter(double d) override;
    std::vector<qcfSectionHandle> Handles() const override;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_d1 = 8;
    double m_d2 = 10;
    double m_height = 10;
};
