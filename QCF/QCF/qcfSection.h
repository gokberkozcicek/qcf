#pragma once
#include "qcfGeometry.h"
class qcfSection
{
	public:
		qcfSection();
		~qcfSection();
		qcfGeometry* Geometry() { return m_geometry.get(); }
protected:
	std::shared_ptr<qcfGeometry> m_geometry;
};

