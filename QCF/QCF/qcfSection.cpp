#include "qcfSection.h"
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>

qcfSection::qcfSection()
{
	m_geometry = std::make_shared<qcfGeometry>();
	SectionType = qcfSectionType::Cylinder;
}

qcfSection::~qcfSection()
{
}

bool qcfSection::SetParameter(const std::string& key, double value)
{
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
