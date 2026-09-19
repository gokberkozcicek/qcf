#pragma once
#include "qcfSection.h"

class qcfTrapezodialSection : public qcfSection
{
public:
    qcfTrapezodialSection();
    qcfTrapezodialSection(double w1, double w2, double height);
    ~qcfTrapezodialSection();

    void CreateShape() override;

private:
    double m_w1 = 5;
    double m_w2 = 10;
    double m_height = 15;
};
