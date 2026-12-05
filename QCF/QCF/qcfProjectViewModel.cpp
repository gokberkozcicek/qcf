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


