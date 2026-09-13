#include "qcfProjectTreeModel.h"

#include "qcfViewItem.h"

qcfProjectTreeModel::qcfProjectTreeModel(
    const std::shared_ptr<qcfProjectViewModel>& root,
    QObject* parent)
    : QAbstractItemModel(parent)
    , m_root(root)
{
}

QModelIndex qcfProjectTreeModel::index(
    int row,
    int column,
    const QModelIndex& parent) const
{
    if (!m_root)
        return {};

    if (row < 0 || column != 0)
        return {};

    // Top level:
    // Project
    if (!parent.isValid())
    {
        if (row != 0)
            return {};

        return createIndex(
            0,
            0,
            m_root.get());
    }

    qcfViewItem* parentItem =
        itemFromIndex(parent);

    if (!parentItem)
        return {};

    const auto& children =
        parentItem->Children();

    if (row >= static_cast<int>(children.size()))
        return {};

    qcfViewItem* childItem =
        children[row].get();

    if (!childItem)
        return {};

    return createIndex(
        row,
        column,
        childItem);
}

QModelIndex qcfProjectTreeModel::parent(
    const QModelIndex& index) const
{
    if (!index.isValid())
        return {};

    qcfViewItem* item =
        itemFromIndex(index);

    if (!item)
        return {};

    // Project root'un parent'ı yok.
    if (item == m_root.get())
        return {};

    qcfViewItem* parentItem =
        item->Parent();

    if (!parentItem)
        return {};

    // Örneğin:
    //
    // Project
    //   └── Station
    //
    // Station'ın parent'ı Project ise
    // Project index'ini döndür.
    if (parentItem == m_root.get())
    {
        return createIndex(
            0,
            0,
            m_root.get());
    }

    qcfViewItem* grandParent =
        parentItem->Parent();

    if (!grandParent)
        return {};

    const auto& siblings =
        grandParent->Children();

    for (int row = 0;
        row < static_cast<int>(siblings.size());
        ++row)
    {
        if (siblings[row].get() == parentItem)
        {
            return createIndex(
                row,
                0,
                parentItem);
        }
    }

    return {};
}

int qcfProjectTreeModel::rowCount(
    const QModelIndex& parent) const
{
    if (!m_root)
        return 0;

    // TreeView'ın en üst seviyesinde
    // sadece Project node'u var.
    if (!parent.isValid())
        return 1;

    qcfViewItem* parentItem =
        itemFromIndex(parent);

    if (!parentItem)
        return 0;

    return static_cast<int>(
        parentItem->Children().size());
}

int qcfProjectTreeModel::columnCount(
    const QModelIndex&) const
{
    return 1;
}

QVariant qcfProjectTreeModel::data(
    const QModelIndex& index,
    int role) const
{
    if (!index.isValid())
        return {};

    qcfViewItem* item =
        itemFromIndex(index);

    if (!item)
        return {};

    if (role == Qt::DisplayRole ||
        role == Qt::EditRole)
    {
        return QString::fromStdString(
            item->Name());
    }

    return {};
}

Qt::ItemFlags qcfProjectTreeModel::flags(
    const QModelIndex& index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    return Qt::ItemIsEnabled |
        Qt::ItemIsSelectable;
}

qcfViewItem* qcfProjectTreeModel::itemFromIndex(
    const QModelIndex& index) const
{
    if (!index.isValid())
        return nullptr;

    return static_cast<qcfViewItem*>(
        index.internalPointer());
}
