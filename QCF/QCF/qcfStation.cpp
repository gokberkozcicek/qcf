#include "qcfStation.h"
#include "qcfSectionFactory.h"

#include <BRep_Builder.hxx>
#include <TopoDS_Compound.hxx>

#include <algorithm>

std::shared_ptr<qcfSection> qcfStation::AddSection(std::shared_ptr<qcfSection> section)
{
    if (section)
        m_sections.push_back(section);
    return section;
}

bool qcfStation::RemoveSection(const qcfSection* section)
{
    const auto it = std::find_if(m_sections.begin(), m_sections.end(),
        [section](const std::shared_ptr<qcfSection>& s) { return s.get() == section; });
    if (it == m_sections.end())
        return false;
    m_sections.erase(it);
    return true;
}

void qcfStation::Layout(const qcfPoint3D& origin)
{
    m_origin = origin;
    qcfPoint3D position = origin;
    for (const auto& section : m_sections)
    {
        section->Position(position);
        position.SetZ(position.Z() + section->Height());
    }
}

double qcfStation::Height() const
{
    double height = 0.0;
    for (const auto& section : m_sections)
        height += section->Height();
    return height;
}

double qcfStation::Volume() const
{
    double volume = 0.0;
    for (const auto& section : m_sections)
        volume += section->Volume();
    return volume;
}

TopoDS_Shape qcfStation::Shape() const
{
    if (m_sections.empty())
        return TopoDS_Shape();

    TopoDS_Compound compound;
    BRep_Builder builder;
    builder.MakeCompound(compound);
    for (const auto& section : m_sections)
    {
        const TopoDS_Shape& shape = section->Geometry()->GetShape();
        if (!shape.IsNull())
            builder.Add(compound, shape);
    }
    return compound;
}

std::shared_ptr<qcfStation> qcfStation::Clone() const
{
    auto copy = std::make_shared<qcfStation>();
    copy->m_name = m_name;
    copy->m_transfer = m_transfer;
    for (const auto& section : m_sections)
        copy->AddSection(qcfSectionFactory::Clone(*section));
    return copy;
}
