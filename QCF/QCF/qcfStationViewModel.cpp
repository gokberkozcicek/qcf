#include "qcfStationViewModel.h"
#include "qcfProject.h"
#include "qcfProjectViewModel.h"
#include "qcfSectionFactory.h"
#include "qcfSectionGroupViewModel.h"

qcfStationViewModel::qcfStationViewModel(std::shared_ptr<qcfStation> station, std::shared_ptr<qcfProject> project)
    : m_station(std::move(station))
    , m_project(project)
{
    setText(QString::fromStdString(m_station->Name()));
    // Top to bottom as in the press: punch, work piece, die.
    for (qcfSectionRole role : { qcfSectionRole::Punch, qcfSectionRole::WorkPiece, qcfSectionRole::Die })
        AddChild(new qcfSectionGroupViewModel(role, m_station));
    DefaultIcon();
}

qcfStationViewModel::~qcfStationViewModel()
{
}

std::vector<qcfCommandType> qcfStationViewModel::SupportedCommands()
{
    return std::vector<qcfCommandType>{
        qcfCommandType::DuplicateStation,
        qcfCommandType::MatchVolume,
        qcfCommandType::DeleteItem
    };
}

void qcfStationViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    Q_UNUSED(item);
    switch (command)
    {
    case qcfCommandType::DuplicateStation:
        if (auto* projectItem = dynamic_cast<qcfProjectViewModel*>(parent()))
            projectItem->DuplicateStation(m_station);
        break;
    case qcfCommandType::MatchVolume:
        if (auto project = m_project.lock())
            project->MatchVolumeToPrevious(m_station.get());
        break;
    case qcfCommandType::DeleteItem:
        if (auto project = m_project.lock())
            project->RemoveStation(m_station.get());
        DeleteItem(this); // deletes this item: nothing may follow
        break;
    default:
        break;
    }
}

qcfPropertyList qcfStationViewModel::Properties()
{
    auto project = m_project.lock();
    const int number = project ? project->StationNumber(m_station.get()) : 0;

    qcfPropertyList properties = qcfViewItem::Properties();
    properties.push_back(qcfProperty::Number("stationNo", "General", "Station no", number, false, 0, 1e6, 0));

    // How the part goes into the next station: shown as an arrow.
    qcfProperty transfer = qcfProperty::Text("transfer", "General", "Transfer to next station", QString(), true);
    transfer.choices = QStringList{ "Direct", "Rotate" };
    transfer.value = m_station->Transfer() == qcfTransferType::Rotate ? 1 : 0;
    properties.push_back(transfer);

    const double volume = m_station->Volume();
    const double workPieceVolume = m_station->WorkPieceVolume();
    properties.push_back(qcfProperty::Number("sections", "Work piece", "Sections", static_cast<double>(m_station->Sections().size()), false, 0, 1e6, 0));
    properties.push_back(qcfProperty::Number("height", "Work piece", "Height (mm)", m_station->Height(), false));
    properties.push_back(qcfProperty::Number("workPieceVolume", "Work piece", "Volume before cut (mm³)", workPieceVolume, false));
    properties.push_back(qcfProperty::Number("removed", "Work piece", "Removed by punch and die (mm³)", workPieceVolume - volume, false, -1e12));
    properties.push_back(qcfProperty::Number("volume", "Work piece", "Volume (mm³)", volume, false));
    if (m_station->CutFailed())
        properties.push_back(qcfProperty::Text("cutFailed", "Work piece", "Cut", "Failed: showing the uncut work piece", false));

    // Cold forging keeps the volume: show the change against the station before.
    if (project && number >= 1)
    {
        const double previousVolume = project->Stations().at(number - 1)->Volume();
        const double change = previousVolume > 0.0 ? (volume - previousVolume) / previousVolume * 100.0 : 0.0;
        properties.push_back(qcfProperty::Number("volumeChange", "Work piece", "Volume vs previous station (%)", change, false, -1e6, 1e6, 2));
    }
    return properties;
}

bool qcfStationViewModel::SetProperty(const std::string& key, const QVariant& value)
{
    if (key == "transfer")
    {
        const qcfTransferType transfer = value.toInt() == 1 ? qcfTransferType::Rotate : qcfTransferType::Direct;
        if (transfer == m_station->Transfer())
            return false;
        m_station->SetTransfer(transfer);
        return true;
    }
    if (key == "name" && qcfViewItem::SetProperty(key, value))
    {
        m_station->SetName(text().toStdString());
        return true;
    }
    return false;
}
