#pragma once

#include "qcfViewItem.h"
#include "qcfPunchSectionsHeaderViewModel.h"
#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfDieSectionsHeaderViewModel.h"


class qcfStationViewModel : public qcfViewItem
{
public:
    qcfStationViewModel();
    ~qcfStationViewModel() override;
    std::vector<qcfCommandType> SupportedCommands() override;

    void ExecuteCommand(
        qcfCommandType command,
        qcfViewItem* item) override;
private:
    qcfPunchSectionsHeaderViewModel* m_punchSectionsHeader = nullptr;
    qcfWorkPieceSectionsHeaderViewModel* m_workPieceSectionsHeader = nullptr;
    qcfDieSectionsHeaderViewModel* m_dieSectionsHeader = nullptr;
};