#include "qcfSectionViewModel.h"
#include "BRepPrimAPI_MakeBox.hxx"
#include "qcfCircularSection.h"
#include <Standard_Failure.hxx>
qcfSectionViewModel::qcfSectionViewModel()
{
	Name("Cylinder");
	m_section = std::make_shared<qcfCircularSection>();
	DefaultIcon();
}

qcfSectionViewModel::~qcfSectionViewModel()
{

}

void qcfSectionViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	if (command==qcfCommandType::DeleteItem)
	{
		DeleteItem(this);
	}
}

std::vector<qcfCommandType> qcfSectionViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{qcfCommandType::DeleteItem};
}

qcfPropertyList qcfSectionViewModel::Properties()
{
	qcfPropertyList properties = qcfViewItem::Properties();
	properties.push_back(qcfProperty::Text("type", "General", "Type", QString::fromStdString(m_section->TypeName()), false));

	for (const qcfSectionParameter& parameter : m_section->Parameters())
	{
		qcfProperty row = qcfProperty::Number(parameter.key, "Dimensions (mm)",
			QString::fromStdString(parameter.name), parameter.value, true, parameter.minimum);
		row.step = 0.5;
		properties.push_back(row);
	}

	properties.push_back(qcfProperty::Number("z", "Result", "Start Z (mm)", m_section->Position().Z(), false, -1e6));
	properties.push_back(qcfProperty::Number("volume", "Result", "Volume (mm³)", Volume(), false));
	return properties;
}

bool qcfSectionViewModel::SetProperty(const std::string& key, const QVariant& value)
{
	if (qcfViewItem::SetProperty(key, value))
		return true;

	bool ok = false;
	const double number = value.toDouble(&ok);
	if (!ok)
		return false;

	double previous = 0.0;
	bool known = false;
	for (const qcfSectionParameter& parameter : m_section->Parameters())
	{
		if (parameter.key == key)
		{
			previous = parameter.value;
			known = true;
		}
	}
	if (!known || previous == number)
		return false;

	try
	{
		return m_section->SetParameter(key, number);
	}
	catch (const Standard_Failure&)
	{
		// OCCT refused the shape: go back to the last good value.
		m_section->SetParameter(key, previous);
		return false;
	}
}
