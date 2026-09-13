#pragma once
#include "qcfViewItem.h"
#include "qcfStationViewModel.h"
class qcfProjectViewModel:public qcfViewItem
{
public:
	qcfProjectViewModel();
	~qcfProjectViewModel();
	void AddStation(std::shared_ptr<qcfStationViewModel> station) { AddChild(station); }
};

