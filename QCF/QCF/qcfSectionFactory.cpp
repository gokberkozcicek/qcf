#include "qcfSectionFactory.h"

#include "qcfCircularSection.h"
#include "qcfHexagonSection.h"
#include "qcfTrapezodialSection.h"

std::shared_ptr<qcfSection> qcfSectionFactory::Create(const std::string& typeKey)
{
    std::shared_ptr<qcfSection> section;
    if (typeKey == CylinderKey)
        section = std::make_shared<qcfCircularSection>();
    else if (typeKey == HexagonKey)
        section = std::make_shared<qcfHexagonSection>();
    else if (typeKey == ConeKey)
        section = std::make_shared<qcfTrapezodialSection>();

    if (section)
        section->SetName(section->TypeName());
    return section;
}

std::shared_ptr<qcfSection> qcfSectionFactory::Clone(const qcfSection& section)
{
    std::shared_ptr<qcfSection> copy = Create(section.TypeKey());
    if (!copy)
        return nullptr;

    copy->SetName(section.Name());
    for (const qcfSectionParameter& parameter : section.Parameters())
        copy->SetParameter(parameter.key, parameter.value);
    return copy;
}

std::vector<std::string> qcfSectionFactory::TypeKeys()
{
    return { CylinderKey, HexagonKey, ConeKey };
}
