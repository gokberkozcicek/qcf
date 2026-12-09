#include "qcfSection.h"
#define _USE_MATH_DEFINES
#include <cmath>
#include <BRepGProp.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <gp_Ax1.hxx>
#include <gp_Trsf.hxx>
#include <GProp_GProps.hxx>

qcfSection::qcfSection()
{
	m_geometry = std::make_shared<qcfGeometry>();
	SectionType = qcfSectionType::Cylinder;
}

qcfSection::~qcfSection()
{
}

TopoDS_Shape qcfSection::RotateAboutAxis(const TopoDS_Shape& shape, const gp_Pnt& origin,
    const gp_Dir& direction, double degrees)
{
    if (shape.IsNull() || std::abs(std::remainder(degrees, 360.0)) < 1e-9)
        return shape;
    gp_Trsf turn;
    const double sign = direction.Z() < 0.0 ? -1.0 : 1.0;
    turn.SetRotation(gp_Ax1(origin, direction), sign * degrees * M_PI / 180.0);
    return BRepBuilderAPI_Transform(shape, turn, true).Shape();
}

qcfSectionParameter qcfSection::RotationParameter(double degrees)
{
    return { "rotation", "Rotation about axis (°)", degrees, -360.0, 360.0, false };
}

std::vector<qcfSectionParameter> qcfSection::Parameters() const
{
    std::vector<qcfSectionParameter> parameters = OwnParameters();
    qcfSectionParameter overlap{ "overlap", "Overlap into previous (mm)", m_overlap, 0.0 };
    // At the end of the Dimensions group (the end groups follow it).
    auto last = parameters.begin();
    for (auto it = parameters.begin(); it != parameters.end(); ++it)
    {
        if (it->group == "Dimensions")
            last = it + 1;
    }
    parameters.insert(last, overlap);
    return parameters;
}

bool qcfSection::SetParameter(const std::string& key, double value)
{
	if (key == "overlap")
	{
		if (!(value >= 0.0) || value > 1e6)
			return false;
		m_overlap = value;
		return true;
	}
	for (const qcfSectionParameter& parameter : Parameters())
	{
		if (parameter.key != key)
			continue;
		if (!(value >= parameter.minimum) || !(value <= parameter.maximum))
			return false;
		if (!ApplyParameter(key, value))
			return false;
		CreateShape();
		return true;
	}
	return false;
}

double qcfSection::Volume() const
{
	const TopoDS_Shape& shape = m_geometry->GetShape();
	if (shape.IsNull())
		return 0.0;

	GProp_GProps properties;
	BRepGProp::VolumeProperties(shape, properties);
	return properties.Mass();
}
