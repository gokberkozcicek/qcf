#include "qcfStationViewModel.h"
#include "qcfProject.h"
#include "qcfSectionFactory.h"
#include "qcfSectionViewModel.h"

qcfStationViewModel::qcfStationViewModel(std::shared_ptr<qcfStation> station, std::shared_ptr<qcfProject> project)
    : m_station(std::move(station))
    , m_project(project)
{
    setText(QString::fromStdString(m_station->Name()));
    for (const auto& section : m_station->Sections())
        AddChild(new qcfSectionViewModel(section, m_station));
    DefaultIcon();
}

qcfStationViewModel::~qcfStationViewModel()
{
}

std::vector<qcfCommandType> qcfStationViewModel::SupportedCommands()
{
    return std::vector<qcfCommandType>{
        qcfCommandType::AddCircularSection,
        qcfCommandType::AddTrapezoidalSection,
        qcfCommandType::AddHexagonSection,
        qcfCommandType::DeleteItem
    };
}

void qcfStationViewModel::AddSection(const char* typeKey)
{
    auto section = m_station->AddSection(qcfSectionFactory::Create(typeKey));
    if (section)
        AddChild(new qcfSectionViewModel(section, m_station));
}

void qcfStationViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    Q_UNUSED(item);
    switch (command)
    {
    case qcfCommandType::AddCircularSection:
        AddSection(qcfSectionFactory::CylinderKey);
        break;
    case qcfCommandType::AddTrapezoidalSection:
        AddSection(qcfSectionFactory::ConeKey);
        break;
    case qcfCommandType::AddHexagonSection:
        AddSection(qcfSectionFactory::HexagonKey);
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

    const double volume = m_station->Volume();
    properties.push_back(qcfProperty::Number("sections", "Work piece", "Sections", static_cast<double>(m_station->Sections().size()), false, 0, 1e6, 0));
    properties.push_back(qcfProperty::Number("height", "Work piece", "Height (mm)", m_station->Height(), false));
    properties.push_back(qcfProperty::Number("volume", "Work piece", "Volume (mm³)", volume, false));

    // Cold forging keeps the volume: show the change against the station before.
    if (project && number > 1)
    {
        const double previousVolume = project->Stations().at(number - 2)->Volume();
        const double change = previousVolume > 0.0 ? (volume - previousVolume) / previousVolume * 100.0 : 0.0;
        properties.push_back(qcfProperty::Number("volumeChange", "Work piece", "Volume vs previous station (%)", change, false, -1e6, 1e6, 2));
    }
    return properties;
}

bool qcfStationViewModel::SetProperty(const std::string& key, const QVariant& value)
{
    if (key == "name" && qcfViewItem::SetProperty(key, value))
    {
        m_station->SetName(text().toStdString());
        return true;
    }
    return false;
}
