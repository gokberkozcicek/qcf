#include "qcfSectionViewModel.h"
#include "qcfSectionGroupViewModel.h"
#include "qcfStation.h"
#include "qcfIcons.h"
#include "qcfSectionFactory.h"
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
		setIcon(qcfIcons::Section(m_section->TypeKey()));
}

TopoDS_Shape qcfSectionViewModel::HighlightShape() const
{
	return m_section ? m_section->Geometry()->GetShape() : TopoDS_Shape();
}

void qcfSectionViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	Q_UNUSED(item);
	if (command == qcfCommandType::Duplicate)
	{
		// A copy right after this section, in the same stack.
		auto station = m_station.lock();
		std::shared_ptr<qcfSection> copy = qcfSectionFactory::Clone(*m_section);
		if (!station || !copy || !parent())
			return;
		const int index = row() + 1;
		station->InsertSection(copy, m_role, index);
		parent()->insertRow(index, new qcfSectionViewModel(copy, station, m_role));
		return;
	}
	if (command == qcfCommandType::CopyToWorkPiece || command == qcfCommandType::CopyToPunch ||
		command == qcfCommandType::CopyToDie)
	{
		const qcfSectionRole role = command == qcfCommandType::CopyToPunch ? qcfSectionRole::Punch
			: command == qcfCommandType::CopyToDie ? qcfSectionRole::Die : qcfSectionRole::WorkPiece;
		auto station = m_station.lock();
		QStandardItem* stationItem = parent() ? parent()->parent() : nullptr;
		if (!station || !stationItem || role == m_role)
			return;
		// The group item of that stack under the same station.
		qcfSectionGroupViewModel* group = nullptr;
		for (int i = 0; i < stationItem->rowCount() && !group; ++i)
		{
			auto* g = dynamic_cast<qcfSectionGroupViewModel*>(stationItem->child(i));
			if (g && g->Role() == role)
				group = g;
		}
		std::shared_ptr<qcfSection> copy = qcfSectionFactory::Clone(*m_section);
		if (!group || !copy)
			return;
		station->AddSection(copy, role);
		group->appendRow(new qcfSectionViewModel(copy, station, role));
		return;
	}
	if (command == qcfCommandType::DeleteItem)
	{
		if (auto station = m_station.lock())
			station->RemoveSection(m_section.get());
		DeleteItem(this); // deletes this item: nothing may follow
	}
}

std::vector<qcfCommandType> qcfSectionViewModel::SupportedCommands()
{
	std::vector<qcfCommandType> commands{ qcfCommandType::Duplicate };
	// Copy to the other stacks of the station.
	if (m_role != qcfSectionRole::WorkPiece)
		commands.push_back(qcfCommandType::CopyToWorkPiece);
	if (m_role != qcfSectionRole::Punch)
		commands.push_back(qcfCommandType::CopyToPunch);
	if (m_role != qcfSectionRole::Die)
		commands.push_back(qcfCommandType::CopyToDie);
	commands.push_back(qcfCommandType::DeleteItem);
	return commands;
}

qcfPropertyList qcfSectionViewModel::Properties()
{
	qcfPropertyList properties = qcfViewItem::Properties();
	// Type: a drop-down of every section type.
	qcfProperty type = qcfProperty::Text("type", "General", "Type", QString(), true);
	int typeIndex = 0;
	const auto& types = qcfSectionFactory::Types();
	for (size_t i = 0; i < types.size(); ++i)
	{
		type.choices << QString::fromStdString(types[i].name);
		if (types[i].key == m_section->TypeKey())
			typeIndex = static_cast<int>(i);
	}
	type.value = typeIndex;
	properties.push_back(type);
	properties.push_back(qcfProperty::Text("role", "General", "Used as", qcfSectionRoleName(m_role), false));

	for (const qcfSectionParameter& parameter : m_section->Parameters())
	{
		qcfProperty row = qcfProperty::Number(parameter.key, QString::fromStdString(parameter.group),
			QString::fromStdString(parameter.name), parameter.value, true, parameter.minimum, parameter.maximum);
		row.step = 0.5;
		if (parameter.isBool)
			row.value = parameter.value > 0.5;
		properties.push_back(row);
	}

	int derivedIndex = 0;
	for (const qcfSection::DerivedValue& derived : m_section->DerivedValues())
		properties.push_back(qcfProperty::Number("derived" + std::to_string(derivedIndex++), "Dimensions",
			QString::fromStdString(derived.name), derived.value, false, -1e6, 1e6, derived.decimals));
	bool hasHeight = false;
	for (const qcfSectionParameter& parameter : m_section->Parameters())
		hasHeight = hasHeight || parameter.key == "height";
	if (!hasHeight) // derived, e.g. a pointed cone's height
		properties.push_back(qcfProperty::Number("derivedHeight", "Result", "Height (mm)", m_section->Height(), false));
	properties.push_back(qcfProperty::Number("z", "Result", "Start Z (mm)", m_section->Position().Z(), false, -1e6));
	properties.push_back(qcfProperty::Number("volume", "Result", "Volume (mm³)", m_section->Volume(), false));
	return properties;
}

bool qcfSectionViewModel::SetProperty(const std::string& key, const QVariant& value)
{
	if (key == "type")
	{
		const auto& types = qcfSectionFactory::Types();
		const int index = value.toInt();
		if (index < 0 || index >= static_cast<int>(types.size()) || types[index].key == m_section->TypeKey())
			return false;
		auto station = m_station.lock();
		std::shared_ptr<qcfSection> changed = qcfSectionFactory::ChangeType(*m_section, types[index].key);
		if (!station || !changed || !station->ReplaceSection(m_section.get(), changed))
			return false;
		m_section = changed;
		setText(QString::fromStdString(m_section->Name()));
		DefaultIcon();
		return true;
	}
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
