#include "qcfCircularSectionViewModel.h"

qcfCircularSectionViewModel::qcfCircularSectionViewModel()
{
	Name("Cylinder");
	m_section = std::make_shared<qcfCircularSection>();
	DefaultIcon();
}

qcfCircularSectionViewModel::~qcfCircularSectionViewModel()
{
}
