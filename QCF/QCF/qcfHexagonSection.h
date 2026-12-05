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

private:
    double m_sw = 12;
    double m_height = 5;
};
