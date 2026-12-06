#pragma once

#include <memory>
#include <string>
#include <vector>

#include <TopoDS_Shape.hxx>

#include "qcfPoint3D.h"
#include "qcfSection.h"
#include "qcfTransferType.h"

// Document model: one forming stage. Holds the work piece as sections
// stacked along +Z from the station origin, bottom section first.
class qcfStation
{
public:
    qcfStation() = default;

    const std::string& Name() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    qcfTransferType Transfer() const { return m_transfer; }
    void SetTransfer(qcfTransferType transfer) { m_transfer = transfer; }

    const std::vector<std::shared_ptr<qcfSection>>& Sections() const { return m_sections; }
    // Appends a section on top of the stack and returns it.
    std::shared_ptr<qcfSection> AddSection(std::shared_ptr<qcfSection> section);
    bool RemoveSection(const qcfSection* section);

    // Moves every section to its place on the stack, starting at origin.
    void Layout(const qcfPoint3D& origin);
    const qcfPoint3D& Origin() const { return m_origin; }

    double Height() const;
    double Volume() const;
    // Compound of the section solids; null when the station is empty.
    TopoDS_Shape Shape() const;

    // Deep copy (new sections with the same type, name and dimensions).
    std::shared_ptr<qcfStation> Clone() const;

private:
    std::string m_name = "Station";
    qcfTransferType m_transfer = qcfTransferType::Direct;
    std::vector<std::shared_ptr<qcfSection>> m_sections;
    qcfPoint3D m_origin;
};
