#include "qcfSectionGroupViewModel.h"
#include "qcfIcons.h"
#include "qcfSectionFactory.h"
#include "qcfSectionViewModel.h"

#include <BRep_Builder.hxx>
#include <TopoDS_Compound.hxx>

#include <algorithm>

qcfSectionGroupViewModel::qcfSectionGroupViewModel(qcfSectionRole role, std::shared_ptr<qcfStation> station)
    : m_role(role)
    , m_station(station)
{
    setText(qcfSectionRoleName(role));
    for (const auto& section : station->Sections(role))
        AddChild(new qcfSectionViewModel(section, station, role));
    DefaultIcon();
}

qcfSectionGroupViewModel::~qcfSectionGroupViewModel()
{
}

void qcfSectionGroupViewModel::DefaultIcon()
{
    setIcon(qcfIcons::Group(m_role));
}

std::vector<qcfCommandType> qcfSectionGroupViewModel::SupportedCommands()
{
    return std::vector<qcfCommandType>{
        qcfCommandType::AddCircularSection,
        qcfCommandType::AddTrapezoidalSection,
        qcfCommandType::AddHexagonSection
    };
}

void qcfSectionGroupViewModel::AddSection(const char* typeKey)
{
    auto station = m_station.lock();
    if (!station)
        return;

    std::shared_ptr<qcfSection> section = qcfSectionFactory::Create(typeKey);
    if (!section)
        return;

    if (m_role != qcfSectionRole::WorkPiece)
    {
        // A tool section as large as the default work piece would cut it
        // all away: start with half the width and a shallow depth.
        for (const qcfSectionParameter& parameter : section->Parameters())
        {
            if (parameter.key == "height")
                section->SetParameter(parameter.key, std::min(parameter.value, 5.0));
            else
                section->SetParameter(parameter.key, parameter.value * 0.5);
        }
    }

    station->AddSection(section, m_role);
    AddChild(new qcfSectionViewModel(section, station, m_role));
}

void qcfSectionGroupViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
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
    default:
        break;
    }
}

qcfPropertyList qcfSectionGroupViewModel::Properties()
{
    qcfPropertyList properties;
    properties.push_back(qcfProperty::Text("name", "General", "Name", text(), false));

    auto station = m_station.lock();
    if (!station)
        return properties;

    const auto& sections = station->Sections(m_role);
    double height = 0.0;
    double volume = 0.0;
    for (const auto& section : sections)
    {
        height += section->Height();
        volume += section->Volume();
    }

    properties.push_back(qcfProperty::Number("sections", "General", "Sections", static_cast<double>(sections.size()), false, 0, 1e6, 0));
    properties.push_back(qcfProperty::Number("height", "General", m_role == qcfSectionRole::WorkPiece ? "Height (mm)" : "Depth (mm)", height, false));
    properties.push_back(qcfProperty::Number("volume", "General", "Volume (mm³)", volume, false));
    return properties;
}

bool qcfSectionGroupViewModel::SetProperty(const std::string& key, const QVariant& value)
{
    // The group names are fixed.
    Q_UNUSED(key);
    Q_UNUSED(value);
    return false;
}

TopoDS_Shape qcfSectionGroupViewModel::HighlightShape() const
{
    auto station = m_station.lock();
    if (!station || station->Sections(m_role).empty())
        return TopoDS_Shape();

    TopoDS_Compound compound;
    BRep_Builder builder;
    builder.MakeCompound(compound);
    for (const auto& section : station->Sections(m_role))
        builder.Add(compound, section->Geometry()->GetShape());
    return compound;
}
