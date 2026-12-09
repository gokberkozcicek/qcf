#include "qcfProject.h"
#include "qcfSectionFactory.h"

#include <BRepBndLib.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <Bnd_Box.hxx>
#include <Standard_Failure.hxx>

#include <algorithm>
#include <cmath>

std::shared_ptr<qcfStation> qcfProject::AddStation(std::shared_ptr<qcfStation> station)
{
    if (!station)
    {
        station = std::make_shared<qcfStation>();
        auto cylinder = qcfSectionFactory::Create(qcfSectionFactory::CylinderKey);

        if (!m_stations.empty())
        {
            const auto& previous = m_stations.back();
            const auto& sections = previous->Sections(qcfSectionRole::WorkPiece);
            const double diameter = sections.empty() ? 0.0 : sections.front()->StartDiameter();
            const double volume = previous->Volume();
            if (diameter > 0.0 && volume > 0.0)
            {
                const double area = 3.14159265358979323846 * diameter * diameter / 4.0;
                cylinder->SetParameter("diameter", diameter);
                cylinder->SetParameter("height", volume / area);
            }
        }

        station->AddSection(cylinder);
        station->SetName("Station " + std::to_string(m_stations.size()));
    }

    m_stations.push_back(station);
    Layout();
    return station;
}

bool qcfProject::RenumberStations()
{
    bool changed = false;
    for (size_t i = 0; i < m_stations.size(); ++i)
    {
        const std::string& name = m_stations[i]->Name();
        bool isDefault = name == "Station";
        if (!isDefault && name.size() > 8 && name.compare(0, 8, "Station ") == 0)
            isDefault = name.find_first_not_of("0123456789", 8) == std::string::npos;
        const std::string wanted = "Station " + std::to_string(i);
        if (isDefault && name != wanted)
        {
            m_stations[i]->SetName(wanted);
            changed = true;
        }
    }
    return changed;
}

bool qcfProject::MoveStation(const qcfStation* station, int index)
{
    const int from = IndexOf(station);
    if (from < 0 || index < 0 || index >= static_cast<int>(m_stations.size()) || index == from)
        return false;
    std::shared_ptr<qcfStation> moved = m_stations[from];
    m_stations.erase(m_stations.begin() + from);
    m_stations.insert(m_stations.begin() + index, moved);
    Layout();
    return true;
}

bool qcfProject::MatchVolumeToPrevious(qcfStation* station)
{
    // Volume is kept through the stations: station 0 is the reference.
    if (IndexOf(station) < 1)
        return false;
    return MatchVolume(station, m_stations[0].get());
}

bool qcfProject::CanMatchVolume(const qcfStation* slave)
{
    if (!slave)
        return false;
    for (const auto& section : slave->Sections(qcfSectionRole::WorkPiece))
        for (const qcfSectionParameter& parameter : section->Parameters())
            if (parameter.key == "height")
                return true;
    return false;
}

bool qcfProject::MatchVolume(qcfStation* station, const qcfStation* master)
{
    if (!station || !master || station == master || IndexOf(station) < 0 || IndexOf(master) < 0)
        return false;
    const double target = master->Volume();
    if (target <= 0.0)
        return false;

    // Top-most work piece section with a height.
    std::shared_ptr<qcfSection> section;
    const auto& sections = station->Sections(qcfSectionRole::WorkPiece);
    for (auto it = sections.rbegin(); it != sections.rend() && !section; ++it)
    {
        for (const qcfSectionParameter& parameter : (*it)->Parameters())
        {
            if (parameter.key == "height")
                section = *it;
        }
    }
    if (!section)
        return false;

    auto heightOf = [&section]()
    {
        for (const qcfSectionParameter& parameter : section->Parameters())
            if (parameter.key == "height")
                return parameter.value;
        return 0.0;
    };
    auto volumeAt = [&](double height)
    {
        section->SetParameter("height", height);
        Layout();
        return station->Volume() - target;
    };

    // Volume grows (almost) linearly with the height; punch/die cuts bend
    // it, so refine with secant steps.
    double h0 = heightOf();
    double f0 = volumeAt(h0);
    double h1 = h0 * 1.1 + 0.1;
    double f1 = volumeAt(h1);
    for (int i = 0; i < 30 && std::abs(f1) > 1e-6 * target; ++i)
    {
        if (f1 == f0)
            break;
        double h2 = h1 - f1 * (h1 - h0) / (f1 - f0);
        if (h2 < 0.01)
            h2 = 0.01;
        h0 = h1; f0 = f1;
        h1 = h2; f1 = volumeAt(h1);
    }
    return true;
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
    // Next number after the highest "Station <n>".
    int highest = static_cast<int>(m_stations.size()) - 1;
    for (const auto& other : m_stations)
    {
        const std::string& name = other->Name();
        if (name.rfind("Station ", 0) == 0)
        {
            try { highest = std::max(highest, std::stoi(name.substr(8))); }
            catch (...) {}
        }
    }
    copy->SetName("Station " + std::to_string(highest + 1));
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

namespace
{
    bool Touches(const qcfSection& section, const gp_Pnt& point, double tolerance)
    {
        const TopoDS_Shape& shape = const_cast<qcfSection&>(section).Geometry()->GetShape();
        if (shape.IsNull())
            return false;

        Bnd_Box box;
        BRepBndLib::Add(shape, box);
        box.Enlarge(tolerance);
        if (box.IsOut(point))
            return false;

        // The picked point lies on a surface: measure its distance to the
        // section's faces. (The solid classifier misses points on the
        // flat faces of prisms such as the hexagon.)
        try
        {
            BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(point).Vertex(), shape);
            if (distance.IsDone() && distance.Value() <= tolerance)
                return true;
            BRepClass3d_SolidClassifier classifier(shape, point, tolerance);
            return classifier.State() == TopAbs_IN;
        }
        catch (const Standard_Failure&)
        {
            return false;
        }
    }
}

std::shared_ptr<qcfSection> qcfProject::SectionAt(const gp_Pnt& point, double tolerance,
    std::shared_ptr<qcfStation>* stationOut) const
{
    // The station whose shape is nearest along X (stations sit side by side).
    std::shared_ptr<qcfStation> station;
    for (const auto& candidate : m_stations)
    {
        if (candidate->Shape().IsNull())
            continue;
        Bnd_Box box;
        BRepBndLib::Add(candidate->Shape(), box);
        for (qcfSectionRole role : { qcfSectionRole::Punch, qcfSectionRole::Die })
            for (const auto& section : candidate->Sections(role))
                BRepBndLib::Add(section->Geometry()->GetShape(), box);
        box.Enlarge(tolerance);
        if (!box.IsOut(point))
        {
            station = candidate;
            break;
        }
    }
    if (stationOut)
        *stationOut = station;
    if (!station)
        return nullptr;

    for (qcfSectionRole role : { qcfSectionRole::Punch, qcfSectionRole::Die, qcfSectionRole::WorkPiece })
    {
        for (const auto& section : station->Sections(role))
        {
            if (Touches(*section, point, tolerance))
                return section;
        }
    }

    // Nothing within the tolerance (a coarse facet of a curved face, a
    // cut face in section view): the nearest work piece section, if near.
    std::shared_ptr<qcfSection> nearest;
    double best = 10.0 * tolerance;
    for (const auto& section : station->Sections(qcfSectionRole::WorkPiece))
    {
        const TopoDS_Shape& shape = section->Geometry()->GetShape();
        if (shape.IsNull())
            continue;
        try
        {
            BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(point).Vertex(), shape);
            if (distance.IsDone() && distance.Value() < best)
            {
                best = distance.Value();
                nearest = section;
            }
        }
        catch (const Standard_Failure&)
        {
        }
    }
    return nearest;
}
