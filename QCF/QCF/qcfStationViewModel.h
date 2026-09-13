#pragma once
#include "qcfViewItem.h"
#include "qcfPunchSectionsHeaderViewModel.h"
#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfDieSectionsHeaderViewModel.h"
class qcfStationViewModel :public qcfViewItem
{
public:
	qcfStationViewModel();
	~qcfStationViewModel();
private:
	std::shared_ptr<qcfPunchSectionsHeaderViewModel> m_punchSectionsHeader;
	std::shared_ptr<qcfWorkPieceSectionsHeaderViewModel> m_workPieceSectionsHeader;
	std::shared_ptr<qcfDieSectionsHeaderViewModel> m_dieSectionsHeader;
};

