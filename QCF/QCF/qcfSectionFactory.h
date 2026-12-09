#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "qcfSection.h"

// All section types in one list. A new type is its qcfSection subclass, a
// line in Types() (qcfSectionFactory.cpp) and, for its tree icon, an
// outline in qcfIcons.cpp. Menus, the property grid and project files pick
// it up from here.
class qcfSectionFactory
{
public:
    static constexpr const char* CylinderKey = "cylinder";
    static constexpr const char* HexagonKey = "hexagon";
    static constexpr const char* ConeKey = "cone";
    static constexpr const char* PointedConeKey = "pointedCone";
    static constexpr const char* TippedConeKey = "tippedCone";
    static constexpr const char* RectangleKey = "rectangle";
    static constexpr const char* TorxKey = "torx";
    static constexpr const char* SphereKey = "sphere";
    static constexpr const char* DCylinderKey = "dCylinder";

    struct Type
    {
        std::string key;    // stored in project files, never change it
        std::string name;   // shown in menus
        std::function<std::shared_ptr<qcfSection>()> create;
    };

    // In menu order.
    static const std::vector<Type>& Types();

    // A section with default dimensions; nullptr for an unknown key.
    static std::shared_ptr<qcfSection> Create(const std::string& typeKey);
    // Same type, name and dimensions; position is set by the next layout.
    static std::shared_ptr<qcfSection> Clone(const qcfSection& section);
    static std::vector<std::string> TypeKeys();
    // A section of another type that keeps what it can of section: its
    // diameter, its height and a name given by the user.
    static std::shared_ptr<qcfSection> ChangeType(const qcfSection& section, const std::string& typeKey);
};
