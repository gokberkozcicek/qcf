#pragma once
#include "qcfViewItem.h"
#include "qcfStationViewModel.h"
class qcfProjectViewModel:public qcfViewItem
{
public:
	qcfProjectViewModel();
	~qcfProjectViewModel();
	void AddStation();
	std::vector<qcfCommandType> SupportedCommands() const override;
	void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
};

