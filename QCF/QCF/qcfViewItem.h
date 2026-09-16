#pragma once

#include <vector>
#include <memory>
#include <string>
#include "qcfCommandType.h"
#pragma once

#include <vector>
#include <memory>
#include <string>
#include "qcfCommandType.h"
#include <QStandardItem>

class qcfViewItem : public QStandardItem
{
public:
    qcfViewItem();
    ~qcfViewItem() override = default;

    virtual std::vector<qcfCommandType> SupportedCommands();

    virtual void ExecuteCommand(
        qcfCommandType command,
        qcfViewItem* item);

    std::string Name() const;

    void Name(const std::string& name);
    void AddChild(qcfViewItem* child)
    {
        if (child)
        {
            appendRow(child);
        }
	}
};


