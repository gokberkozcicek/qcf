#include "qcfViewItem.h"

qcfViewItem::qcfViewItem()
    : QStandardItem()
{
    DefaultIcon();
}

std::vector<qcfCommandType> qcfViewItem::SupportedCommands()
{
    return std::vector<qcfCommandType>{};
}

void qcfViewItem::ExecuteCommand(
    qcfCommandType command,
    qcfViewItem* item)
{
    Q_UNUSED(command);
    Q_UNUSED(item);
}

std::string qcfViewItem::Name() const
{
    return text().toStdString();
}

void qcfViewItem::DefaultIcon()
{
}

void qcfViewItem::Name(const std::string& name)
{
    setText(QString::fromStdString(name));
}
