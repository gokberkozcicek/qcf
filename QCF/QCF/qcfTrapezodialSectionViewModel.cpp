#include "qcfTrapezodialSectionViewModel.h"

qcfTrapezoidalSectionViewModel::qcfTrapezoidalSectionViewModel()
{
	Name("Trapezoidal");
	m_section = std::make_shared<qcfTrapezodialSection>();
	DefaultIcon();
}

qcfTrapezoidalSectionViewModel::~qcfTrapezoidalSectionViewModel()
{
}
