#include "qcfSectionFactory.h"

#include "qcfCircularSection.h"
#include "qcfDCylinderSection.h"
#include "qcfHexagonSection.h"
#include "qcfRectangleSection.h"
#include "qcfSphereSection.h"
#include "qcfTorxSection.h"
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
        { DCylinderKey, "D-cut cylinder", &Make<qcfDCylinderSection> },
        { ConeKey, "Truncated cone", &Make<qcfTrapezodialSection> },
        { PointedConeKey, "Pointed cone", &Make<qcfPointedConeSection> },
        { TippedConeKey, "Cone with tip", &Make<qcfTippedConeSection> },
        { HexagonKey, "Hexagonal prism", &Make<qcfHexagonSection> },
        { RectangleKey, "Rectangular prism", &Make<qcfRectangleSection> },
        { TorxKey, "Torx", &Make<qcfTorxSection> },
        { SphereKey, "Sphere", &Make<qcfSphereSection> },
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

std::shared_ptr<qcfSection> qcfSectionFactory::ChangeType(const qcfSection& section, const std::string& typeKey)
{
    std::shared_ptr<qcfSection> changed = Create(typeKey);
    if (!changed)
        return nullptr;

    // A name the user typed stays; the default name follows the type.
    if (section.Name() != section.TypeName())
        changed->SetName(section.Name());

    if (section.StartDiameter() > 0.0)
        changed->SetDiameter(section.StartDiameter());

    // Every parameter the new type also has (height, taper, fillet,
    // rotation, overlap, ...) keeps its value. A few passes: a value may
    // be limited by another one set later.
    std::vector<qcfSectionParameter> pending;
    for (const qcfSectionParameter& parameter : section.Parameters())
    {
        for (const qcfSectionParameter& own : changed->Parameters())
            if (own.key == parameter.key)
                pending.push_back(parameter);
    }
    for (int pass = 0; pass < 3 && !pending.empty(); ++pass)
    {
        std::vector<qcfSectionParameter> retry;
        for (const qcfSectionParameter& parameter : pending)
        {
            double current = 0.0;
            for (const qcfSectionParameter& own : changed->Parameters())
                if (own.key == parameter.key)
                    current = own.value;
            if (current != parameter.value && !changed->SetParameter(parameter.key, parameter.value))
                retry.push_back(parameter);
        }
        pending = std::move(retry);
    }
    return changed;
}
