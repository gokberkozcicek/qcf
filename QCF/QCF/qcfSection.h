#pragma once
#include "qcfGeometry.h"
#include "qcfSectionType.h"
#include "qcfPoint3D.h"
#include <string>
#include <vector>

// An editable dimension of a section (mm).
struct qcfSectionParameter
{
	std::string key;   // stable id, e.g. "diameter"
	std::string name;  // label, e.g. "Diameter D"
	double value = 0.0;
	double minimum = 0.01;
	double maximum = 1e6;
	// A length (mm). False for an angle (degrees): not scaled like sizes.
	bool isLength = true;
};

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
		virtual std::string TypeName() const { return "Section"; }
		// Type id used in project files (see qcfSectionFactory).
		virtual std::string TypeKey() const { return ""; }
		const std::string& Name() const { return m_name; }
		void SetName(const std::string& name) { m_name = name; }
		// Editable dimensions, in display order.
		virtual std::vector<qcfSectionParameter> Parameters() const { return {}; }
		// Sets one dimension and rebuilds the shape. Returns false for an
		// unknown key or a value below the parameter's minimum.
		bool SetParameter(const std::string& key, double value);
		// Diameter at the start (position) and at the end of the section,
		// used to start a new section where the previous one ends.
		virtual double StartDiameter() const { return 0.0; }
		virtual double EndDiameter() const { return StartDiameter(); }
		// Sets every diameter-like dimension to d (a new section then
		// continues the previous one). Returns false if refused.
		virtual bool SetDiameter(double d) { (void)d; return false; }
		// Values that follow from the dimensions, shown read-only:
		// (label, value, decimals).
		struct DerivedValue { std::string name; double value; int decimals; };
		virtual std::vector<DerivedValue> DerivedValues() const { return {}; }
		// Volume of the current shape (mm3).
		double Volume() const;
	protected:
		// Writes the value into the member behind key; false if unknown.
		virtual bool ApplyParameter(const std::string& key, double value) { return false; }
protected:
	std::shared_ptr<qcfGeometry> m_geometry;
	qcfPoint3D m_position;
	std::string m_name;
};

