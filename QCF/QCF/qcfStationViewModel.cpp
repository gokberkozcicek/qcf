#include "qcfStationViewModel.h"

qcfStationViewModel::qcfStationViewModel()
{
	Name("New Station");
	setText("New Station");

	// 2. Alt baþlýklarý ham pointer olarak oluþturun
	m_punchSectionsHeader = new qcfPunchSectionsHeaderViewModel();
	m_workPieceSectionsHeader = new qcfWorkPieceSectionsHeaderViewModel();
	m_dieSectionsHeader = new qcfDieSectionsHeaderViewModel();

	AddChild(m_punchSectionsHeader);
	AddChild(m_workPieceSectionsHeader);
	AddChild(m_dieSectionsHeader);

}

qcfStationViewModel::~qcfStationViewModel()
{
}

std::vector<qcfCommandType> qcfStationViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{qcfCommandType::DeleteStation};
}

void qcfStationViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    if (command == qcfCommandType::DeleteStation)
    {
        QAbstractItemModel* model = this->model();
        if (!model)
            return;
        QModelIndex selfIndex = this->index();
        QModelIndex parentIndex = selfIndex.parent();
        model->removeRow(selfIndex.row(), parentIndex);
    }
}
