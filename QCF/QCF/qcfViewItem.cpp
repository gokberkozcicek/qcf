#include "qcfViewItem.h"

qcfViewItem::qcfViewItem()
    : QStandardItem()
{
    // Names are edited in the property grid only, not in the tree.
    setEditable(false);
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

qcfPropertyList qcfViewItem::Properties()
{
    return { qcfProperty::Text("name", "General", "Name", text(), true) };
}

bool qcfViewItem::SetProperty(const std::string& key, const QVariant& value)
{
    if (key == "name")
    {
        const QString name = value.toString().trimmed();
        if (name.isEmpty() || name == text())
            return false;
        setText(name);
        return true;
    }
    return false;
}
