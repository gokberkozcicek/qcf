#pragma once
#include "qcfGeometry.h"
#include "qcfSectionType.h"
#include "qcfPoint3D.h"
class qcfSection
{
	public:
		qcfSection();
		virtual ~qcfSection();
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
		// Parametric length along the section axis. Used for stacking
		// sections instead of the bounding box, which is enlarged by the
		// shape tolerance and would leave tiny gaps between sections.
		virtual double Height() const { return m_geometry->Height(); }
		void Direction(const gp_Dir& direction)
		{
			m_geometry->Direction(direction);
			CreateShape();
		}
protected:
	std::shared_ptr<qcfGeometry> m_geometry;
	qcfPoint3D m_position;
};

