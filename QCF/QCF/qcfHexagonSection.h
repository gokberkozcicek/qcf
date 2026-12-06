#pragma once
#include "qcfSection.h"

class qcfHexagonSection : public qcfSection
{
public:
    qcfHexagonSection();
    qcfHexagonSection(double sw);
    ~qcfHexagonSection();

    void CreateShape() override;
    double Height() const override { return m_height; }
    std::string TypeName() const override { return "Hexagon"; }
    std::string TypeKey() const override { return "hexagon"; }
    std::vector<qcfSectionParameter> Parameters() const override;

protected:
    bool ApplyParameter(const std::string& key, double value) override;

private:
    double m_sw = 12;
    double m_height = 5;
};
