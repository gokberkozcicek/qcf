#pragma once

#include <memory>
#include <string>
#include <vector>

#include "qcfStation.h"

#include <gp_Pnt.hxx>

// Document model root: the forming sequence, station by station. Owns all
// data; the tree items and the viewer only show it. Saved by
// qcfProjectSerializer.
class qcfProject
{
public:
    qcfProject() = default;

    const std::string& Name() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }
    // Takes over the name, distance and stations of other (undo/redo
    // restores a saved state into the project the windows hold).
    void AssignFrom(const qcfProject& other)
    {
        m_name = other.m_name;
        m_distanceBetweenStations = other.m_distanceBetweenStations;
        m_stations = other.m_stations;
    }

    double DistanceBetweenStations() const { return m_distanceBetweenStations; }
    void SetDistanceBetweenStations(double distance) { m_distanceBetweenStations = distance; }

    const std::vector<std::shared_ptr<qcfStation>>& Stations() const { return m_stations; }
    // Appends a station. Without an argument the new station starts with one
    // cylinder: after another station it has that station's base diameter
    // and the same volume (cold forging keeps the volume); otherwise the
    // default cylinder. Duplicate copies a station as it is.
    std::shared_ptr<qcfStation> AddStation(std::shared_ptr<qcfStation> station = nullptr);
    bool RemoveStation(const qcfStation* station);
    // Moves the station to index in the sequence.
    bool MoveStation(const qcfStation* station, int index);
    // Default names ("Station" or "Station <n>") follow the order again:
    // "Station 0", "Station 1", ...; names the user typed stay. True if a
    // name changed.
    bool RenumberStations();
    // Changes the height of the station's top work piece section that has
    // one, so the station's volume (after the cut) equals station 0's.
    // False if there is nothing to match or no such section.
    bool MatchVolumeToPrevious(qcfStation* station);
    // Gives slave the volume of master by changing the height of slave's
    // top-most work piece section that has a height.
    bool MatchVolume(qcfStation* slave, const qcfStation* master);
    // Whether slave has a work piece section with a height.
    static bool CanMatchVolume(const qcfStation* slave);
    // Inserts a copy of the station right after it; nullptr if the station
    // is not in this project.
    std::shared_ptr<qcfStation> DuplicateStation(const qcfStation* station);
    // 0-based position, -1 if the station is not in this project.
    int IndexOf(const qcfStation* station) const;
    // Station number shown to the user (1-based), 0 if not found.
    // Stations are numbered from 0 (station 0: the cut-off, the volume
    // reference).
    int StationNumber(const qcfStation* station) const { return IndexOf(station); }

    // The section a picked surface point belongs to. Punch and die sections
    // come first: on a cavity wall the point lies on the tool, and the
    // tool is what was clicked. Then the work piece sections. tolerance
    // covers the faceting of the displayed surfaces. Returns the station
    // in station (also when no section matched but the point is near it).
    std::shared_ptr<qcfSection> SectionAt(const gp_Pnt& point, double tolerance,
        std::shared_ptr<qcfStation>* station = nullptr) const;

    // Places stations along +X and stacks their sections.
    void Layout();

private:
    std::string m_name = "Untitled Project";
    double m_distanceBetweenStations = 20.0;
    std::vector<std::shared_ptr<qcfStation>> m_stations;
};
