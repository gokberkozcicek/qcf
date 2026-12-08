#pragma once

#include <memory>
#include "qcfViewItem.h"
#include "qcfStation.h"

class qcfProject;

// Tree item for one station; its children are the work piece, punch and
// die groups.
// The data lives in qcfStation (document model).
class qcfStationViewModel : public qcfViewItem
{
public:
    qcfStationViewModel(std::shared_ptr<qcfStation> station, std::shared_ptr<qcfProject> project);
    ~qcfStationViewModel() override;

    const std::shared_ptr<qcfStation>& Station() const { return m_station; }
    std::vector<qcfCommandType> SupportedCommands() override;
    void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
    qcfPropertyList Properties() override;
    bool SetProperty(const std::string& key, const QVariant& value) override;
    TopoDS_Shape HighlightShape() const override { return m_station->Shape(); }
    void DefaultIcon() override {
        setIcon(QIcon(":/QCF/icons/flag.png"));
    }

private:
    std::shared_ptr<qcfStation> m_station;
    std::weak_ptr<qcfProject> m_project;
};
