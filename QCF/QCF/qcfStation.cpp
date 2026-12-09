#include <cstdio>
#include "qcfStation.h"
#include "qcfSectionFactory.h"

#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <BRepGProp.hxx>
#include <BRep_Builder.hxx>
#include <GProp_GProps.hxx>
#include <Standard_Failure.hxx>
#include <TopTools_ListOfShape.hxx>
#include <TopoDS_Compound.hxx>

#include <algorithm>

const std::vector<std::shared_ptr<qcfSection>>& qcfStation::Sections(qcfSectionRole role) const
{
    switch (role)
    {
    case qcfSectionRole::Punch: return m_punch;
    case qcfSectionRole::Die: return m_die;
    default: return m_sections;
    }
}

std::vector<std::shared_ptr<qcfSection>>& qcfStation::List(qcfSectionRole role)
{
    return const_cast<std::vector<std::shared_ptr<qcfSection>>&>(
        static_cast<const qcfStation*>(this)->Sections(role));
}

std::shared_ptr<qcfSection> qcfStation::AddSection(std::shared_ptr<qcfSection> section, qcfSectionRole role)
{
    if (section)
        List(role).push_back(section);
    return section;
}

std::shared_ptr<qcfSection> qcfStation::InsertSection(std::shared_ptr<qcfSection> section, qcfSectionRole role, int index)
{
    if (!section)
        return section;
    auto& list = List(role);
    index = std::clamp(index, 0, static_cast<int>(list.size()));
    list.insert(list.begin() + index, section);
    return section;
}

bool qcfStation::MoveSection(const qcfSection* section, int index)
{
    for (auto* list : { &m_sections, &m_punch, &m_die })
    {
        const auto it = std::find_if(list->begin(), list->end(),
            [section](const std::shared_ptr<qcfSection>& s) { return s.get() == section; });
        if (it == list->end())
            continue;
        if (index < 0 || index >= static_cast<int>(list->size()))
            return false;
        const int from = static_cast<int>(it - list->begin());
        if (from == index)
            return false;
        std::shared_ptr<qcfSection> moved = *it;
        list->erase(it);
        list->insert(list->begin() + index, moved);
        return true;
    }
    return false;
}

std::vector<std::shared_ptr<qcfSection>> qcfStation::PlacingOrder(qcfSectionRole role) const
{
    std::vector<std::shared_ptr<qcfSection>> sections = Sections(role);
    // The list runs the default way; the other order places it reversed.
    if (Order(role) != DefaultOrder(role))
        std::reverse(sections.begin(), sections.end());
    return sections;
}

double qcfStation::StackHeight(qcfSectionRole role) const
{
    return StackHeight(PlacingOrder(role));
}

bool qcfStation::RemoveSection(const qcfSection* section)
{
    for (auto* list : { &m_sections, &m_punch, &m_die })
    {
        const auto it = std::find_if(list->begin(), list->end(),
            [section](const std::shared_ptr<qcfSection>& s) { return s.get() == section; });
        if (it != list->end())
        {
            list->erase(it);
            return true;
        }
    }
    return false;
}

bool qcfStation::ReplaceSection(const qcfSection* section, std::shared_ptr<qcfSection> replacement)
{
    if (!replacement)
        return false;
    for (auto* list : { &m_sections, &m_punch, &m_die })
    {
        for (auto& s : *list)
        {
            if (s.get() == section)
            {
                s = replacement;
                return true;
            }
        }
    }
    return false;
}

bool qcfStation::RoleOf(const qcfSection* section, qcfSectionRole& role) const
{
    for (qcfSectionRole r : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
    {
        for (const auto& s : Sections(r))
        {
            if (s.get() == section)
            {
                role = r;
                return true;
            }
        }
    }
    return false;
}

std::string qcfStation::LayoutKey(const qcfPoint3D& origin) const
{
    std::string key = std::to_string(origin.X()) + "," + std::to_string(origin.Y()) + "," + std::to_string(origin.Z());
    for (qcfStackOrder order : m_order)
        key += order == qcfStackOrder::TopDown ? "T" : "B";
    for (const auto* list : { &m_sections, &m_punch, &m_die })
    {
        key += "|";
        for (const auto& section : *list)
        {
            char pointer[32];
            std::snprintf(pointer, sizeof(pointer), "%p", static_cast<const void*>(section.get()));
            key += std::string(";") + pointer + section->TypeKey();
            for (const qcfSectionParameter& parameter : section->Parameters())
            {
                char value[48];
                std::snprintf(value, sizeof(value), ":%.17g", parameter.value);
                key += parameter.key + value;
            }
        }
    }
    return key;
}

void qcfStation::Layout(const qcfPoint3D& origin)
{
    // Unchanged since the last layout: keep the shape (the cut is slow).
    const std::string key = LayoutKey(origin);
    if (key == m_layoutKey && !m_shape.IsNull())
        return;
    m_layoutKey = key;

    m_origin = origin;

    // Work piece: upwards from the origin.
    const gp_Dir up(0.0, 0.0, 1.0);
    const gp_Dir down(0.0, 0.0, -1.0);
    // Each section after the first starts its overlap inside the one
    // before it.
    qcfPoint3D position = origin;
    const auto workPiece = PlacingOrder(qcfSectionRole::WorkPiece);
    for (size_t i = 0; i < workPiece.size(); ++i)
    {
        const auto& section = workPiece[i];
        if (i > 0)
            position.SetZ(position.Z() - section->Overlap());
        section->Direction(up);
        section->Position(position);
        position.SetZ(position.Z() + section->Height());
    }

    // Punch: from the top face into the work piece.
    const auto punch = PlacingOrder(qcfSectionRole::Punch);
    for (size_t i = 0; i < punch.size(); ++i)
    {
        const auto& section = punch[i];
        if (i > 0)
            position.SetZ(position.Z() + section->Overlap());
        section->Direction(down);
        section->Position(position);
        position.SetZ(position.Z() - section->Height());
    }

    // Die: from the bottom face into the work piece.
    position = origin;
    const auto die = PlacingOrder(qcfSectionRole::Die);
    for (size_t i = 0; i < die.size(); ++i)
    {
        const auto& section = die[i];
        if (i > 0)
            position.SetZ(position.Z() - section->Overlap());
        section->Direction(up);
        section->Position(position);
        position.SetZ(position.Z() + section->Height());
    }

    ComputeShape();
}

namespace
{
    TopoDS_Shape MakeCompound(const std::vector<std::shared_ptr<qcfSection>>& sections)
    {
        TopoDS_Compound compound;
        BRep_Builder builder;
        builder.MakeCompound(compound);
        for (const auto& section : sections)
        {
            const TopoDS_Shape& shape = section->Geometry()->GetShape();
            if (!shape.IsNull())
                builder.Add(compound, shape);
        }
        return compound;
    }

    double VolumeOf(const TopoDS_Shape& shape)
    {
        if (shape.IsNull())
            return 0.0;
        GProp_GProps properties;
        BRepGProp::VolumeProperties(shape, properties);
        return properties.Mass();
    }
}

void qcfStation::ComputeShape()
{
    m_cutFailed = false;
    m_shape.Nullify();
    m_volume = 0.0;
    m_workPieceVolume = 0.0;

    if (m_sections.empty())
        return;

    // Overlapping sections are fused into one solid, so the common part
    // counts once in the volume.
    const auto placed = PlacingOrder(qcfSectionRole::WorkPiece);
    bool overlapping = false;
    for (size_t i = 1; i < placed.size(); ++i)
        overlapping = overlapping || placed[i]->Overlap() > 0.0;

    TopoDS_Shape workPiece = MakeCompound(m_sections);
    if (overlapping)
    {
        try
        {
            TopTools_ListOfShape first, rest;
            first.Append(placed.front()->Geometry()->GetShape());
            for (size_t i = 1; i < placed.size(); ++i)
                rest.Append(placed[i]->Geometry()->GetShape());
            BRepAlgoAPI_Fuse fuse;
            fuse.SetArguments(first);
            fuse.SetTools(rest);
            fuse.Build();
            if (fuse.IsDone() && !fuse.HasErrors())
            {
                // Merge the faces split by the fuse.
                ShapeUpgrade_UnifySameDomain unify(fuse.Shape(), true, true, true);
                unify.Build();
                workPiece = unify.Shape();
            }
            else
            {
                m_cutFailed = true;
            }
        }
        catch (const Standard_Failure&)
        {
            m_cutFailed = true;
        }
    }
    m_shape = workPiece;
    m_workPieceVolume = VolumeOf(workPiece);

    if (HasTools())
    {
        TopTools_ListOfShape arguments;
        if (overlapping)
            arguments.Append(workPiece);
        else
            for (const auto& section : m_sections)
                arguments.Append(section->Geometry()->GetShape());

        TopTools_ListOfShape tools;
        for (const auto* list : { &m_punch, &m_die })
            for (const auto& section : *list)
                tools.Append(section->Geometry()->GetShape());

        try
        {
            BRepAlgoAPI_Cut cut;
            cut.SetArguments(arguments);
            cut.SetTools(tools);
            cut.Build();
            if (cut.IsDone() && !cut.HasErrors())
                m_shape = cut.Shape();
            else
                m_cutFailed = true;
        }
        catch (const Standard_Failure&)
        {
            m_cutFailed = true;
        }
    }

    m_volume = VolumeOf(m_shape);
}

double qcfStation::StackHeight(const std::vector<std::shared_ptr<qcfSection>>& sections)
{
    double height = 0.0;
    for (size_t i = 0; i < sections.size(); ++i)
        height += sections[i]->Height() - (i > 0 ? sections[i]->Overlap() : 0.0);
    return height;
}

double qcfStation::Height() const
{
    return StackHeight(qcfSectionRole::WorkPiece);
}

double qcfStation::WorkPieceVolume() const
{
    return m_workPieceVolume;
}

std::shared_ptr<qcfStation> qcfStation::Clone() const
{
    auto copy = std::make_shared<qcfStation>();
    copy->m_name = m_name;
    copy->m_transfer = m_transfer;
    for (int i = 0; i < 3; ++i)
        copy->m_order[i] = m_order[i];
    for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        for (const auto& section : Sections(role))
            copy->AddSection(qcfSectionFactory::Clone(*section), role);
    copy->Layout(m_origin);
    return copy;
}
