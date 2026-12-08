#include "qcfSectionViewModel.h"
#include "qcfStation.h"
#include "qcfIcons.h"
#include <Standard_Failure.hxx>

qcfSectionViewModel::qcfSectionViewModel(std::shared_ptr<qcfSection> section, std::shared_ptr<qcfStation> station,
	qcfSectionRole role)
	: m_section(std::move(section))
	, m_station(station)
	, m_role(role)
{
	setText(QString::fromStdString(m_section->Name()));
	DefaultIcon();
}

qcfSectionViewModel::~qcfSectionViewModel()
{
}

void qcfSectionViewModel::DefaultIcon()
{
	if (m_section)
		setIcon(qcfIcons::Section(m_section->TypeKey(), m_role));
}

TopoDS_Shape qcfSectionViewModel::HighlightShape() const
{
	return m_section ? m_section->Geometry()->GetShape() : TopoDS_Shape();
}

void qcfSectionViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	Q_UNUSED(item);
	if (command == qcfCommandType::DeleteItem)
	{
		if (auto station = m_station.lock())
			station->RemoveSection(m_section.get());
		DeleteItem(this); // deletes this item: nothing may follow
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
	properties.push_back(qcfProperty::Text("role", "General", "Used as", qcfSectionRoleName(m_role), false));

	for (const qcfSectionParameter& parameter : m_section->Parameters())
	{
		qcfProperty row = qcfProperty::Number(parameter.key, "Dimensions (mm)",
			QString::fromStdString(parameter.name), parameter.value, true, parameter.minimum);
		row.step = 0.5;
		properties.push_back(row);
	}

	properties.push_back(qcfProperty::Number("z", "Result", "Start Z (mm)", m_section->Position().Z(), false, -1e6));
	properties.push_back(qcfProperty::Number("volume", "Result", "Volume (mm³)", m_section->Volume(), false));
	return properties;
}

bool qcfSectionViewModel::SetProperty(const std::string& key, const QVariant& value)
{
	if (key == "name")
	{
		if (!qcfViewItem::SetProperty(key, value))
			return false;
		m_section->SetName(text().toStdString());
		return true;
	}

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
