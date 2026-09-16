#include "qcfSection.h"

qcfSection::qcfSection()
{
	m_geometry = std::make_shared<qcfGeometry>();
}

qcfSection::~qcfSection()
{
}
