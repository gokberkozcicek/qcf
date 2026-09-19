#include "qcfTrapezodialSectionViewModel.h"

qcfTrapezodialSectionViewModel::qcfTrapezodialSectionViewModel()
{
	Name("Cylinder");
	m_section = std::make_shared<qcfTrapezodialSection>();
	DefaultIcon();
}

qcfTrapezodialSectionViewModel::~qcfTrapezodialSectionViewModel()
{
}
