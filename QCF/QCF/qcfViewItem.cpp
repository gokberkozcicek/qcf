#include "qcfViewItem.h"

#include <algorithm>

qcfViewItem::qcfViewItem()
{
}

qcfViewItem::~qcfViewItem()
{
}

const std::string& qcfViewItem::Name() const noexcept
{
    return m_name;
}

void qcfViewItem::Name(
    const std::string& name)
{
    m_name = name;
}


std::vector<
    std::shared_ptr<qcfViewItem>
>& qcfViewItem::Children() noexcept
{
    return m_children;
}

const std::vector<
    std::shared_ptr<qcfViewItem>
>& qcfViewItem::Children() const noexcept
{
    return m_children;
}

void qcfViewItem::AddChild(
    const std::shared_ptr<qcfViewItem>& child)
{
    if (!child)
        return;

    child->m_parent = this;

    m_children.push_back(child);
}
qcfViewItem* qcfViewItem::Parent() const noexcept
{
    return m_parent;
}

void qcfViewItem::RemoveChild(
    const std::shared_ptr<qcfViewItem>& child)
{
    if (!child)
        return;

    auto it = std::find(
        m_children.begin(),
        m_children.end(),
        child
    );

    if (it != m_children.end())
    {
        m_children.erase(it);
    }
}

std::vector<qcfCommandType> qcfViewItem::SupportedCommands() const
{
    return std::vector<qcfCommandType>();
}

void qcfViewItem::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
}

