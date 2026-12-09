#pragma once

#include <memory>
#include <string>
#include <vector>

#include <TopoDS_Shape.hxx>

#include "qcfPoint3D.h"
#include "qcfSection.h"
#include "qcfSectionRole.h"
#include "qcfTransferType.h"

// Order of a section stack in its list: the first section at the bottom
// (BottomUp) or at the top (TopDown).
enum class qcfStackOrder
{
    BottomUp,
    TopDown
};

// Document model: one forming stage.
//
// Work piece sections are stacked along +Z from the station origin, bottom
// section first. Punch sections are stacked downwards from the top of the
// work piece (first section at the top face), die sections upwards from
// its bottom (first section at the bottom face). The station's shape is the
// work piece minus the punch and die sections. Each stack's order can be
// turned around (Order / SetOrder); the defaults are the ones above.
class qcfStation
{
public:
    qcfStation() = default;

    const std::string& Name() const { return m_name; }
    void SetName(const std::string& name) { m_name = name; }

    qcfTransferType Transfer() const { return m_transfer; }
    void SetTransfer(qcfTransferType transfer) { m_transfer = transfer; }

    const std::vector<std::shared_ptr<qcfSection>>& Sections(
        qcfSectionRole role = qcfSectionRole::WorkPiece) const;
    // Appends a section to the end of its stack and returns it.
    std::shared_ptr<qcfSection> AddSection(
        std::shared_ptr<qcfSection> section,
        qcfSectionRole role = qcfSectionRole::WorkPiece);
    // Inserts a section into a stack at index (clamped to the end).
    std::shared_ptr<qcfSection> InsertSection(std::shared_ptr<qcfSection> section, qcfSectionRole role, int index);
    // Moves the section to index within its own stack.
    bool MoveSection(const qcfSection* section, int index);
    // Stack order of a role, and the default (work piece and die bottom
    // up, punch top down).
    qcfStackOrder Order(qcfSectionRole role) const { return m_order[static_cast<int>(role)]; }
    void SetOrder(qcfSectionRole role, qcfStackOrder order) { m_order[static_cast<int>(role)] = order; }
    static qcfStackOrder DefaultOrder(qcfSectionRole role)
    {
        return role == qcfSectionRole::Punch ? qcfStackOrder::TopDown : qcfStackOrder::BottomUp;
    }
    // The stack in placing order: from the face it starts at (work piece:
    // the bottom; punch: the top face; die: the bottom face) outwards.
    std::vector<std::shared_ptr<qcfSection>> PlacingOrder(qcfSectionRole role) const;
    // Height of a stack less its overlaps.
    double StackHeight(qcfSectionRole role) const;
    // Removes the section from whichever stack holds it.
    bool RemoveSection(const qcfSection* section);
    // Puts replacement in the place of section (same stack, same position).
    bool ReplaceSection(const qcfSection* section, std::shared_ptr<qcfSection> replacement);
    // Stack holding the section; false if this station does not hold it.
    bool RoleOf(const qcfSection* section, qcfSectionRole& role) const;
    bool HasTools() const { return !m_punch.empty() || !m_die.empty(); }

    // Moves every section to its place, starting at origin, and computes
    // the cut shape. Call after any section changed.
    void Layout(const qcfPoint3D& origin);
    const qcfPoint3D& Origin() const { return m_origin; }

    // Height of the work piece stack.
    double Height() const;
    // Height of a stack of sections, less their overlaps.
    static double StackHeight(const std::vector<std::shared_ptr<qcfSection>>& sections);
    // Work piece volume before the cut (sum of its sections).
    double WorkPieceVolume() const;
    // Volume of the shape after the cut.
    double Volume() const { return m_volume; }
    // Work piece minus punch and die (as of the last Layout); null when
    // there is no work piece.
    const TopoDS_Shape& Shape() const { return m_shape; }
    // True when the last cut failed; Shape() is then the uncut work piece.
    bool CutFailed() const { return m_cutFailed; }

    // Deep copy (new sections with the same type, name and dimensions).
    std::shared_ptr<qcfStation> Clone() const;

private:
    std::vector<std::shared_ptr<qcfSection>>& List(qcfSectionRole role);
    void ComputeShape();

    std::string m_name = "Station";
    qcfTransferType m_transfer = qcfTransferType::Direct;
    std::vector<std::shared_ptr<qcfSection>> m_sections;
    std::vector<std::shared_ptr<qcfSection>> m_punch;
    std::vector<std::shared_ptr<qcfSection>> m_die;
    qcfStackOrder m_order[3] = { qcfStackOrder::BottomUp, qcfStackOrder::TopDown, qcfStackOrder::BottomUp };
    qcfPoint3D m_origin;
    TopoDS_Shape m_shape;
    double m_volume = 0.0;
    double m_workPieceVolume = 0.0;   // before the cut, overlaps counted once
    bool m_cutFailed = false;
    // What the last layout was made from (origin, sections and their
    // dimensions); the same again skips the boolean cut.
    std::string m_layoutKey;
    std::string LayoutKey(const qcfPoint3D& origin) const;
};
