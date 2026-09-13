#include "qcfStationViewModel.h"

qcfStationViewModel::qcfStationViewModel()
{
	m_punchSectionsHeader = std::make_shared<qcfPunchSectionsHeaderViewModel>();
	m_workPieceSectionsHeader = std::make_shared<qcfWorkPieceSectionsHeaderViewModel>();
	m_dieSectionsHeader = std::make_shared<qcfDieSectionsHeaderViewModel>();

	AddChild(m_punchSectionsHeader);
	AddChild(m_workPieceSectionsHeader);
	AddChild(m_dieSectionsHeader);
}

qcfStationViewModel::~qcfStationViewModel()
{
}
