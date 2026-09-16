#include "qcfProjectViewModel.h"

qcfProjectViewModel::qcfProjectViewModel()
{
	Name("New Project");
}

qcfProjectViewModel::~qcfProjectViewModel()
{
}

void qcfProjectViewModel::CreateStation()
{
	auto* newStation = new qcfStationViewModel();

	std::string stationName = "Station " + std::to_string(rowCount() + 1);
	newStation->Name(stationName);
	AddChild(newStation);
}

std::vector<qcfCommandType> qcfProjectViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{
		qcfCommandType::CreateStation
	};
}


void qcfProjectViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	CreateStation();
}
