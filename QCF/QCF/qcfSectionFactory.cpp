#include "qcfSectionFactory.h"

#include "qcfCircularSection.h"
#include "qcfHexagonSection.h"
#include "qcfPointedConeSection.h"
#include "qcfTippedConeSection.h"
#include "qcfTrapezodialSection.h"

namespace
{
    template <class T>
    std::shared_ptr<qcfSection> Make()
    {
        return std::make_shared<T>();
    }
}

const std::vector<qcfSectionFactory::Type>& qcfSectionFactory::Types()
{
    static const std::vector<Type> types = {
        { CylinderKey, "Cylinder", &Make<qcfCircularSection> },
        { ConeKey, "Cone", &Make<qcfTrapezodialSection> },
        { PointedConeKey, "Pointed cone", &Make<qcfPointedConeSection> },
        { TippedConeKey, "Cone with tip", &Make<qcfTippedConeSection> },
        { HexagonKey, "Hexagon", &Make<qcfHexagonSection> },
    };
    return types;
}

std::shared_ptr<qcfSection> qcfSectionFactory::Create(const std::string& typeKey)
{
    for (const Type& type : Types())
    {
        if (type.key != typeKey)
            continue;
        std::shared_ptr<qcfSection> section = type.create();
        section->SetName(section->TypeName());
        return section;
    }
    return nullptr;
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
    std::vector<std::string> keys;
    for (const Type& type : Types())
        keys.push_back(type.key);
    return keys;
}
