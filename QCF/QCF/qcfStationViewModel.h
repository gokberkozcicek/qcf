#pragma once

#include "qcfViewItem.h"
#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfTransferType.h"

// One forming stage. Only the work piece is modelled (no tooling): its
// sections are stacked from the station origin upwards (+Z).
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
    qcfPropertyList Properties() override;
    int StationId() const { return m_stationId; }
    void StationId(int id) { m_stationId = id; }
    // Work piece shape of this station (null when it has no sections).
    TopoDS_Shape GetUnionShape();
    double WorkPieceVolume();
    double WorkPieceHeight();
    void Position(qcfPoint3D position)
    {
        m_position = position;
        m_workPieceSectionsHeader->Position(position, false, 0.0);
    }
    void DefaultIcon() override {
        setIcon(QIcon(":/QCF/icons/flag.png"));
    }
private:
    qcfWorkPieceSectionsHeaderViewModel* m_workPieceSectionsHeader = nullptr;
    int m_stationId = 0;
    qcfPoint3D m_position;
};
