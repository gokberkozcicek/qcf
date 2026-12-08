#include "qcfProjectViewModel.h"
#include "qcfStationViewModel.h"

qcfProjectViewModel::qcfProjectViewModel(std::shared_ptr<qcfProject> project)
	: m_project(std::move(project))
{
	setText(QString::fromStdString(m_project->Name()));
	for (const auto& station : m_project->Stations())
		AddChild(new qcfStationViewModel(station, m_project));
	DefaultIcon();
}

qcfProjectViewModel::~qcfProjectViewModel()
{
}

void qcfProjectViewModel::CreateStation()
{
	auto station = m_project->AddStation();
	AddChild(new qcfStationViewModel(station, m_project));
}

void qcfProjectViewModel::DuplicateStation(const std::shared_ptr<qcfStation>& station)
{
	auto copy = m_project->DuplicateStation(station.get());
	if (!copy)
		return;
	auto* item = new qcfStationViewModel(copy, m_project);
	insertRow(m_project->IndexOf(copy.get()), item);
}

std::vector<qcfCommandType> qcfProjectViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{
		qcfCommandType::CreateStation
	};
}

void qcfProjectViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	Q_UNUSED(item);
	if (command == qcfCommandType::CreateStation)
	{
		CreateStation();
	}
}

qcfPropertyList qcfProjectViewModel::Properties()
{
	qcfPropertyList properties = qcfViewItem::Properties();
	properties.push_back(qcfProperty::Number("stations", "General", "Stations", static_cast<double>(m_project->Stations().size()), false, 0, 1e6, 0));
	properties.push_back(qcfProperty::Number("distance", "Layout", "Distance between stations (mm)", m_project->DistanceBetweenStations(), true, 0.0));
	return properties;
}

bool qcfProjectViewModel::SetProperty(const std::string& key, const QVariant& value)
{
	if (key == "distance")
	{
		const double distance = value.toDouble();
		if (distance < 0.0 || distance == m_project->DistanceBetweenStations())
			return false;
		m_project->SetDistanceBetweenStations(distance);
		return true;
	}
	if (key == "name" && qcfViewItem::SetProperty(key, value))
	{
		m_project->SetName(text().toStdString());
		return true;
	}
	return false;
}
