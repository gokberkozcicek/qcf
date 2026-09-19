#pragma once
#include "qcfGeometry.h"
#include "qcfSectionType.h"
#include "qcfPoint3D.h"
class qcfSection
{
	public:
		qcfSection();
		~qcfSection();
		qcfGeometry* Geometry() { return m_geometry.get(); }
		qcfSectionType SectionType;
		int Id() const { return m_geometry->Id(); }
		const qcfPoint3D& Position() const
		{
			return m_position;
		}

		void Position(qcfPoint3D position)
		{
			m_position = position;
			CreateShape();
		}
		virtual void CreateShape(){}
protected:
	std::shared_ptr<qcfGeometry> m_geometry;
	qcfPoint3D m_position;
};

