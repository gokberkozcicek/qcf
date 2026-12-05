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

private:
    double m_d1 = 8;
    double m_d2 = 10;
    double m_height = 10;
};
