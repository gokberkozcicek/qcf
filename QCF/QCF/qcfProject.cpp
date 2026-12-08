#include "qcfProject.h"
#include "qcfSectionFactory.h"

#include <algorithm>

std::shared_ptr<qcfStation> qcfProject::AddStation(std::shared_ptr<qcfStation> station)
{
    if (!station)
    {
        if (!m_stations.empty())
        {
            station = m_stations.back()->Clone();
        }
        else
        {
            station = std::make_shared<qcfStation>();
            station->AddSection(qcfSectionFactory::Create(qcfSectionFactory::CylinderKey));
        }
        station->SetName("Station " + std::to_string(m_stations.size() + 1));
    }

    m_stations.push_back(station);
    Layout();
    return station;
}

bool qcfProject::RemoveStation(const qcfStation* station)
{
    const auto it = std::find_if(m_stations.begin(), m_stations.end(),
        [station](const std::shared_ptr<qcfStation>& s) { return s.get() == station; });
    if (it == m_stations.end())
        return false;
    m_stations.erase(it);
    Layout();
    return true;
}

std::shared_ptr<qcfStation> qcfProject::DuplicateStation(const qcfStation* station)
{
    const int index = IndexOf(station);
    if (index < 0)
        return nullptr;

    std::shared_ptr<qcfStation> copy = station->Clone();
    copy->SetName(station->Name() + " (copy)");
    m_stations.insert(m_stations.begin() + index + 1, copy);
    Layout();
    return copy;
}

int qcfProject::IndexOf(const qcfStation* station) const
{
    for (size_t i = 0; i < m_stations.size(); ++i)
    {
        if (m_stations[i].get() == station)
            return static_cast<int>(i);
    }
    return -1;
}

void qcfProject::Layout()
{
    qcfPoint3D origin;
    for (const auto& station : m_stations)
    {
        station->Layout(origin);
        origin.SetX(origin.X() + m_distanceBetweenStations);
    }
}
