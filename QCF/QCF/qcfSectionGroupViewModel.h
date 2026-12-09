#pragma once

#include <memory>
#include "qcfViewItem.h"
#include "qcfSectionRole.h"
#include "qcfStation.h"

// Tree item for one section stack of a station: the work piece, the punch
// or the die. Its children are the sections of that stack.
class qcfSectionGroupViewModel : public qcfViewItem
{
public:
    qcfSectionGroupViewModel(qcfSectionRole role, std::shared_ptr<qcfStation> station);
    ~qcfSectionGroupViewModel() override;

    qcfSectionRole Role() const { return m_role; }
    std::shared_ptr<qcfStation> Station() const { return m_station.lock(); }
    std::vector<qcfCommandType> SupportedCommands() override;
    void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
    qcfPropertyList Properties() override;
    bool SetProperty(const std::string& key, const QVariant& value) override;
    TopoDS_Shape HighlightShape() const override;
    void DefaultIcon() override;

    // Adds a section of the given type to the stack and to the tree.
    void AddSection(const std::string& typeKey) override;

private:
    qcfSectionRole m_role;
    std::weak_ptr<qcfStation> m_station;
};
