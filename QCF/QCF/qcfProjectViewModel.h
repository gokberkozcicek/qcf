#pragma once
#include "qcfViewItem.h"
#include "qcfStationViewModel.h"
class qcfProjectViewModel:public qcfViewItem
{
public:
	qcfProjectViewModel();
	~qcfProjectViewModel();
	void CreateStation();
	std::vector<qcfCommandType> SupportedCommands()  override;
	void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
};

