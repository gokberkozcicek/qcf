#pragma once

#include <QAbstractItemModel>
#include "qcfProjectViewModel.h"
#include <memory>
#include "qcfViewItem.h"

class qcfProjectTreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit qcfProjectTreeModel(
        const std::shared_ptr<qcfProjectViewModel>& root,
        QObject* parent = nullptr);

    ~qcfProjectTreeModel() override = default;

    QModelIndex index(
        int row,
        int column,
        const QModelIndex& parent = QModelIndex()) const override;

    QModelIndex parent(
        const QModelIndex& index) const override;

    int rowCount(
        const QModelIndex& parent = QModelIndex()) const override;

    int columnCount(
        const QModelIndex& parent = QModelIndex()) const override;

    QVariant data(
        const QModelIndex& index,
        int role = Qt::DisplayRole) const override;

    Qt::ItemFlags flags(
        const QModelIndex& index) const override;

    qcfViewItem* itemFromIndex(
        const QModelIndex& index) const;

private:
    std::shared_ptr<qcfProjectViewModel> m_root;
};
