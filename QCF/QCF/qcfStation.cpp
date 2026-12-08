#include <cstdio>
#include "qcfStation.h"
#include "qcfSectionFactory.h"

#include <BRepAlgoAPI_Cut.hxx>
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
    qcfPoint3D position = origin;
    for (const auto& section : m_sections)
    {
        section->Direction(up);
        section->Position(position);
        position.SetZ(position.Z() + section->Height());
    }

    // Punch: from the top face into the work piece.
    for (const auto& section : m_punch)
    {
        section->Direction(down);
        section->Position(position);
        position.SetZ(position.Z() - section->Height());
    }

    // Die: from the bottom face into the work piece.
    position = origin;
    for (const auto& section : m_die)
    {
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

    if (m_sections.empty())
        return;

    const TopoDS_Shape workPiece = MakeCompound(m_sections);
    m_shape = workPiece;

    if (HasTools())
    {
        TopTools_ListOfShape arguments;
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

double qcfStation::Height() const
{
    double height = 0.0;
    for (const auto& section : m_sections)
        height += section->Height();
    return height;
}

double qcfStation::WorkPieceVolume() const
{
    double volume = 0.0;
    for (const auto& section : m_sections)
        volume += section->Volume();
    return volume;
}

std::shared_ptr<qcfStation> qcfStation::Clone() const
{
    auto copy = std::make_shared<qcfStation>();
    copy->m_name = m_name;
    copy->m_transfer = m_transfer;
    for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        for (const auto& section : Sections(role))
            copy->AddSection(qcfSectionFactory::Clone(*section), role);
    copy->Layout(m_origin);
    return copy;
}
