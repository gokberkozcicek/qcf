#include "qcfHexagonSectionViewModel.h"

qcfHexagonSectionViewModel::qcfHexagonSectionViewModel()
{
	Name("Hexagon");

	m_section = std::make_shared<qcfHexagonSection>();
	DefaultIcon();
}

qcfHexagonSectionViewModel::~qcfHexagonSectionViewModel()
{
}
