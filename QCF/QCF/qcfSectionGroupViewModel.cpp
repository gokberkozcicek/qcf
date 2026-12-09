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
        qcfCommandType::AddSection
    };
}

void qcfSectionGroupViewModel::AddSection(const std::string& typeKey)
{
    auto station = m_station.lock();
    if (!station)
        return;

    std::shared_ptr<qcfSection> section = qcfSectionFactory::Create(typeKey);
    if (!section)
        return;

    // Start where the stack ends: the diameter of the previous section.
    // The first punch / die section starts at half the work piece face it
    // cuts into (a full-width tool would remove the whole face).
    const auto& stack = station->Sections(m_role);
    const auto& workPiece = station->Sections(qcfSectionRole::WorkPiece);
    double diameter = 0.0;
    // Turned around, the new (last) section sits before the start of the
    // previous one.
    if (!stack.empty())
        diameter = station->Order(m_role) == qcfStation::DefaultOrder(m_role)
            ? stack.back()->EndDiameter() : stack.back()->StartDiameter();
    else if (m_role == qcfSectionRole::Punch && !workPiece.empty())
        diameter = workPiece.back()->EndDiameter() * 0.5;
    else if (m_role == qcfSectionRole::Die && !workPiece.empty())
        diameter = workPiece.front()->StartDiameter() * 0.5;
    if (diameter > 0.0)
        section->SetDiameter(diameter);

    if (m_role != qcfSectionRole::WorkPiece)
    {
        // Shallow to start with.
        for (const qcfSectionParameter& parameter : section->Parameters())
        {
            if (parameter.key == "height")
                section->SetParameter(parameter.key, std::min(parameter.value, 5.0));
        }
    }

    station->AddSection(section, m_role);
    AddChild(new qcfSectionViewModel(section, station, m_role));
}

void qcfSectionGroupViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    // Sections are added through AddSection(typeKey).
    Q_UNUSED(command);
    Q_UNUSED(item);
}

qcfPropertyList qcfSectionGroupViewModel::Properties()
{
    qcfPropertyList properties;
    properties.push_back(qcfProperty::Text("name", "General", "Name", text(), false));

    auto station = m_station.lock();
    if (!station)
        return properties;

    const auto& sections = station->Sections(m_role);
    const double height = station->StackHeight(m_role);
    double volume = 0.0;
    if (m_role == qcfSectionRole::WorkPiece)
        volume = station->WorkPieceVolume();   // overlaps counted once
    else
        for (const auto& section : sections)
            volume += section->Volume();

    properties.push_back(qcfProperty::Number("sections", "General", "Sections", static_cast<double>(sections.size()), false, 0, 1e6, 0));
    properties.push_back(qcfProperty::Number("height", "General", m_role == qcfSectionRole::WorkPiece ? "Height (mm)" : "Depth (mm)", height, false));
    properties.push_back(qcfProperty::Number("volume", "General", "Volume (mm³)", volume, false));

    // Where the first section of the list goes.
    qcfProperty order = qcfProperty::Text("order", "General", "Sort method", QString(), true);
    order.choices = QStringList{ "Bottom to top", "Top to bottom" };
    order.value = station->Order(m_role) == qcfStackOrder::TopDown ? 1 : 0;
    properties.push_back(order);
    return properties;
}

bool qcfSectionGroupViewModel::SetProperty(const std::string& key, const QVariant& value)
{
    // The group names are fixed; the sort method can change.
    auto station = m_station.lock();
    if (key != "order" || !station)
        return false;
    const qcfStackOrder order = value.toInt() == 1 ? qcfStackOrder::TopDown : qcfStackOrder::BottomUp;
    if (order == station->Order(m_role))
        return false;
    station->SetOrder(m_role, order);
    return true;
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
