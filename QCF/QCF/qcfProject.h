#pragma once

#include <memory>
#include <string>
#include <vector>

#include "qcfStation.h"

// Document model root: the forming sequence, station by station. Owns all
// data; the tree items and the viewer only show it. Saved by
// qcfProjectSerializer.
class qcfProject
{
public:
    qcfProject() = default;

    const std::string& Name() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    double DistanceBetweenStations() const { return m_distanceBetweenStations; }
    void SetDistanceBetweenStations(double distance) { m_distanceBetweenStations = distance; }

    const std::vector<std::shared_ptr<qcfStation>>& Stations() const { return m_stations; }
    // Appends a station. Without an argument the new station starts as a
    // copy of the last one (the next forming stage starts from the part the
    // previous stage made), or with one default cylinder if there is none.
    std::shared_ptr<qcfStation> AddStation(std::shared_ptr<qcfStation> station = nullptr);
    bool RemoveStation(const qcfStation* station);
    // Inserts a copy of the station right after it; nullptr if the station
    // is not in this project.
    std::shared_ptr<qcfStation> DuplicateStation(const qcfStation* station);
    // 0-based position, -1 if the station is not in this project.
    int IndexOf(const qcfStation* station) const;
    // Station number shown to the user (1-based), 0 if not found.
    int StationNumber(const qcfStation* station) const { return IndexOf(station) + 1; }

    // Places stations along +X and stacks their sections.
    void Layout();

private:
    std::string m_name = "Untitled Project";
    double m_distanceBetweenStations = 20.0;
    std::vector<std::shared_ptr<qcfStation>> m_stations;
};
