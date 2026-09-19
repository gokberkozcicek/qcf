#pragma once
#include "qcfSection.h"

class qcfHexagonSection : public qcfSection
{
public:
    qcfHexagonSection();
    qcfHexagonSection(double sw);
    ~qcfHexagonSection();

    void CreateShape() override;

private:
    double m_sw = 12;
    double m_height = 5;
};
