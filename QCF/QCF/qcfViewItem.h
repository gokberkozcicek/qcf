#pragma once

#include <vector>
#include <memory>
#include <string>
#include "qcfCommandType.h"
#include "qcfProperty.h"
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
    // Rows for the property grid. The default is an editable name.
    virtual qcfPropertyList Properties();
    // Applies an edit from the property grid. Returns true if the item
    // changed (the caller then rebuilds the geometry and the view).
    virtual bool SetProperty(const std::string& key, const QVariant& value);
    virtual void DefaultIcon();
    void Name(const std::string& name);
    void AddChild(qcfViewItem* child)
    {
        if (child)
        {
            appendRow(child);
        }
	}
    void DeleteItem(qcfViewItem* child)
    {
        QAbstractItemModel* model = this->model();
        if (!model)
            return;
        QModelIndex selfIndex = this->index();
        QModelIndex parentIndex = selfIndex.parent();
        model->removeRow(selfIndex.row(), parentIndex);
	}
};


