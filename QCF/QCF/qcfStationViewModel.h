#pragma once

#include "qcfViewItem.h"
#include "qcfPunchSectionsHeaderViewModel.h"
#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfDieSectionsHeaderViewModel.h"
#include "qcfTransferType.h"

class qcfStationViewModel : public qcfViewItem
{
public:
    qcfStationViewModel();
    ~qcfStationViewModel() override;
    std::vector<qcfCommandType> SupportedCommands() override;
    qcfTransferType TransferType;
    void ExecuteCommand(
        qcfCommandType command,
        qcfViewItem* item) override;
	int StationId() const { return m_stationId; }
	void StationId(int id) { m_stationId = id; }
	TopoDS_Shape GetUnionShape();
    void Position(qcfPoint3D position)
    {
        m_position = position;
        double wpHeight = m_workPieceSectionsHeader->GetWorkpieceHeight();
        m_punchSectionsHeader->Position(position,true, wpHeight);
        m_workPieceSectionsHeader->Position(position,true,0);
        m_dieSectionsHeader->Position(position,false, wpHeight);
    }
    void DefaultIcon() override {
        setIcon(QIcon(":/QCF/icons/flag.png"));
    }
private:
    qcfPunchSectionsHeaderViewModel* m_punchSectionsHeader = nullptr;
    qcfWorkPieceSectionsHeaderViewModel* m_workPieceSectionsHeader = nullptr;
    qcfDieSectionsHeaderViewModel* m_dieSectionsHeader = nullptr;
	int m_stationId = 0;
    qcfPoint3D m_position;
};