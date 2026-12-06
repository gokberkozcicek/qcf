#include "qcfProjectViewModel.h"

qcfProjectViewModel::qcfProjectViewModel()
{
	Name("New Project");
	DefaultIcon();
}

qcfProjectViewModel::~qcfProjectViewModel()
{
}

void qcfProjectViewModel::CreateStation()
{
	auto* newStation = new qcfStationViewModel();

	std::string stationName = "Station";
	newStation->Name(stationName);
	AddChild(newStation);
	RenumberStations();
	RecalculatePositions();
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

std::vector<qcfStationViewModel*> qcfProjectViewModel::GetStations()
{
	std::vector<qcfStationViewModel*> stations;

	for (int i = 0; i < rowCount(); ++i)
	{
		QStandardItem* item = child(i);

		if (auto* station = dynamic_cast<qcfStationViewModel*>(item))
		{
			stations.push_back(station);
		}
	}

	return stations;
}

void qcfProjectViewModel::RenumberStations()
{
	auto stations = GetStations();

	for (size_t i = 0; i < stations.size(); ++i)
	{

		stations[i]->StationId(i+1);
	}
}

void qcfProjectViewModel::RecalculatePositions()
{
	qcfPoint3D m_lastStationPoint;

	auto stations = GetStations();

	for (size_t i = 0; i < stations.size(); ++i)
	{
		stations[i]->Position(m_lastStationPoint);
		m_lastStationPoint.SetX(m_lastStationPoint.X() + m_distanceBetweenStations);
	}
}

qcfPropertyList qcfProjectViewModel::Properties()
{
	qcfPropertyList properties = qcfViewItem::Properties();
	properties.push_back(qcfProperty::Number("stations", "General", "Stations", static_cast<double>(GetStations().size()), false, 0, 1e6, 0));
	properties.push_back(qcfProperty::Number("distance", "Layout", "Distance between stations (mm)", m_distanceBetweenStations, true, 0.0));
	return properties;
}

bool qcfProjectViewModel::SetProperty(const std::string& key, const QVariant& value)
{
	if (key == "distance")
	{
		const double distance = value.toDouble();
		if (distance < 0.0 || distance == m_distanceBetweenStations)
			return false;
		m_distanceBetweenStations = distance;
		return true;
	}
	return qcfViewItem::SetProperty(key, value);
}
