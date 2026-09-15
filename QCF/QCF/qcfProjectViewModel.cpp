#include "qcfProjectViewModel.h"

qcfProjectViewModel::qcfProjectViewModel()
{
	Name("New Project");
}

qcfProjectViewModel::~qcfProjectViewModel()
{
}

void qcfProjectViewModel::AddStation()
{
	std::shared_ptr<qcfStationViewModel> newStation =
		std::make_shared<qcfStationViewModel>();
	newStation->Name("Station " + std::to_string(Children().size() + 1));
	AddChild(newStation);
}

std::vector<qcfCommandType> qcfProjectViewModel::SupportedCommands() const
{
	return std::vector<qcfCommandType> {qcfCommandType::AddStation};
}

void qcfProjectViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	AddStation();
}
