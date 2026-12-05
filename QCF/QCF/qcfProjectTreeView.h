#pragma once
#include <QTreeView>
#include <QMouseEvent>
class qcfProjectTreeView : public QTreeView
{
    Q_OBJECT

public:
    explicit qcfProjectTreeView(QWidget* parent = nullptr)
        : QTreeView(parent)
    {
    }

protected:
    // Right click only adjusts the selection. The menu itself comes from
    // Qt's customContextMenuRequested (policy Qt::CustomContextMenu), so it
    // opens once and at the platform's usual moment.
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::RightButton)
        {
            const QModelIndex index =
                indexAt(event->position().toPoint());

            // Keep a multi-selection when right clicking one of its items.
            if (!index.isValid() ||
                (selectionModel() && selectionModel()->isSelected(index)))
            {
                return;
            }
        }

        QTreeView::mousePressEvent(event);
    }
};
