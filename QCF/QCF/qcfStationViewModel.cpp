#include "qcfStationViewModel.h"
#include "qcfProjectViewModel.h"

qcfStationViewModel::qcfStationViewModel()
{
    Name("New Station");
    TransferType = qcfTransferType::Direct;
    m_workPieceSectionsHeader = new qcfWorkPieceSectionsHeaderViewModel();
    AddChild(m_workPieceSectionsHeader);
    DefaultIcon();
}

qcfStationViewModel::~qcfStationViewModel()
{
}

std::vector<qcfCommandType> qcfStationViewModel::SupportedCommands()
{
    return std::vector<qcfCommandType>{qcfCommandType::DeleteItem};
}

void qcfStationViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    if (command == qcfCommandType::DeleteItem)
    {
        DeleteItem(item);
    }
}

TopoDS_Shape qcfStationViewModel::GetUnionShape()
{
    // An empty compound (all work piece sections deleted) is not IsNull().
    if (m_workPieceSectionsHeader->rowCount() == 0)
        return TopoDS_Shape();

    return m_workPieceSectionsHeader->GetCompoundShape();
}

double qcfStationViewModel::WorkPieceVolume()
{
    return m_workPieceSectionsHeader->TotalVolume();
}

double qcfStationViewModel::WorkPieceHeight()
{
    return m_workPieceSectionsHeader->TotalHeight();
}

qcfPropertyList qcfStationViewModel::Properties()
{
    qcfPropertyList properties = qcfViewItem::Properties();
    properties.push_back(qcfProperty::Number("stationId", "General", "Station no", m_stationId, false, 0, 1e6, 0));

    const double volume = WorkPieceVolume();
    properties.push_back(qcfProperty::Number("height", "Work piece", "Height (mm)", WorkPieceHeight(), false));
    properties.push_back(qcfProperty::Number("volume", "Work piece", "Volume (mm³)", volume, false));

    // Cold forging keeps the volume: show the change against the station before.
    qcfStationViewModel* previous = nullptr;
    if (auto* project = dynamic_cast<qcfProjectViewModel*>(parent()))
    {
        for (qcfStationViewModel* station : project->GetStations())
        {
            if (station == this)
                break;
            previous = station;
        }
    }
    if (previous)
    {
        const double previousVolume = previous->WorkPieceVolume();
        const double change = previousVolume > 0.0 ? (volume - previousVolume) / previousVolume * 100.0 : 0.0;
        properties.push_back(qcfProperty::Number("volumeChange", "Work piece", "Volume vs previous station (%)", change, false, -1e6, 1e6, 2));
    }
    return properties;
}
