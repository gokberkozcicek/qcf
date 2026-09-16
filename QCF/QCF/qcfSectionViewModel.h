#pragma once
#include "qcfViewItem.h"
#include "qcfSection.h"
class qcfSectionViewModel :public qcfViewItem
{
	public:
		qcfSectionViewModel();
		~qcfSectionViewModel();
		qcfGeometry* Geometry() { return m_section->Geometry(); }
protected:
	std::shared_ptr<qcfSection> m_section;
};

