#pragma once

#include <vector>
#include <memory>
#include <string>
#include "qcfCommandType.h"
class qcfViewItem
{
public:
    qcfViewItem();
    virtual ~qcfViewItem();

    const std::string& Name() const noexcept;
    void Name(const std::string& name);
    qcfViewItem* Parent() const noexcept;

    std::vector<std::shared_ptr<qcfViewItem>>& Children() noexcept;

    const std::vector<std::shared_ptr<qcfViewItem>>& Children() const noexcept;

    void AddChild(const std::shared_ptr<qcfViewItem>& child);

    void RemoveChild(const std::shared_ptr<qcfViewItem>& child);

	virtual std::vector< qcfCommandType> SupportedCommands() const;
	virtual void ExecuteCommand(qcfCommandType command, qcfViewItem* item);
private:
    std::string m_name;
    qcfViewItem* m_parent = nullptr;
    std::vector<std::shared_ptr<qcfViewItem>> m_children;
};
