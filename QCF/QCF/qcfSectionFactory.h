#pragma once

#include <memory>
#include <string>
#include <vector>

#include "qcfSection.h"

// Creates sections from their type key ("cylinder", "hexagon", "cone"),
// the name stored in project files.
class qcfSectionFactory
{
public:
    static constexpr const char* CylinderKey = "cylinder";
    static constexpr const char* HexagonKey = "hexagon";
    static constexpr const char* ConeKey = "cone";

    // A section with default dimensions; nullptr for an unknown key.
    static std::shared_ptr<qcfSection> Create(const std::string& typeKey);
    // Same type, name and dimensions; position is set by the next layout.
    static std::shared_ptr<qcfSection> Clone(const qcfSection& section);
    static std::vector<std::string> TypeKeys();
};
