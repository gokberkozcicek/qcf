#include "qcfSection.h"

qcfSection::qcfSection()
{
	m_geometry = std::make_shared<qcfGeometry>();
	SectionType = qcfSectionType::Cylinder;
}

qcfSection::~qcfSection()
{
}
