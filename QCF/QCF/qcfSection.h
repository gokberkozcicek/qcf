#pragma once
#include "qcfGeometry.h"
#include "qcfSectionType.h"
#include "qcfPoint3D.h"
#include <algorithm>
#include <functional>
#include <map>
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
	// Property grid group.
	std::string group = "Dimensions";
	// A check box: value 0 or 1.
	bool isBool = false;
};

// A drag handle of a section, in the section's own frame: r along world +X
// (radial), z along the section direction from its position. Dragging
// moves it along +X (radial) or along the direction (axial) by offset mm;
// value(offset) is the parameter's new value.
struct qcfSectionHandle
{
	std::string key;      // parameter it changes
	double r = 0.0;
	double z = 0.0;
	bool axial = false;
	bool angle = false;   // drawn as a ball (an angle), else as a cube
	std::function<double(double)> value;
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
		// Editable dimensions, in display order: the type's own ones and
		// the overlap.
		std::vector<qcfSectionParameter> Parameters() const;
		// How far the section reaches back into the one before it (mm);
		// the first section of a stack ignores it.
		double Overlap() const { return m_overlap; }
		// Parameters read from a file of a newer version that this version
		// does not know: kept and written back unchanged.
		std::map<std::string, double>& UnknownParameters() { return m_unknownParameters; }
		const std::map<std::string, double>& UnknownParameters() const { return m_unknownParameters; }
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
		// Drag handles for the viewer, captured from the current values.
		virtual std::vector<qcfSectionHandle> Handles() const { return {}; }
		// Half width in the X-Z cut (section view outline).
		virtual double SideHalfWidth() const { return std::max(StartDiameter(), EndDiameter()) / 2.0; }
		// Largest distance from the axis seen from above (top view).
		virtual double PlanRadius() const { return SideHalfWidth(); }
		// Size label in the section view; empty for the usual diameter.
		virtual std::string DimensionLabel() const { return ""; }
		// Volume of the current shape (mm3).
		double Volume() const;
	protected:
		// shape turned about the section axis (origin, direction) by
		// degrees, counter-clockwise seen from +Z.
		static TopoDS_Shape RotateAboutAxis(const TopoDS_Shape& shape, const gp_Pnt& origin,
			const gp_Dir& direction, double degrees);
		// Property grid row for a rotation about the axis.
		static qcfSectionParameter RotationParameter(double degrees);
		// The dimensions of the type.
		virtual std::vector<qcfSectionParameter> OwnParameters() const { return {}; }
		// Writes the value into the member behind key; false if unknown.
		virtual bool ApplyParameter(const std::string& key, double value) { return false; }
protected:
	std::shared_ptr<qcfGeometry> m_geometry;
	qcfPoint3D m_position;
	std::string m_name;
	double m_overlap = 0.0;
	std::map<std::string, double> m_unknownParameters;
};

