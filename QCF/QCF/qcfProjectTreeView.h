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

signals:
    void contextMenuRequested(const QPoint& pos);

protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::RightButton)
        {
            const QModelIndex index =
                indexAt(event->pos());

            if (!index.isValid())
                return;

            if (selectionModel() &&
                selectionModel()->isSelected(index))
            {
                emit customContextMenuRequested(
                    event->pos()
                );

                return;
            }

            QTreeView::mousePressEvent(event);

            emit customContextMenuRequested(
                event->pos()
            );

            return;
        }

        QTreeView::mousePressEvent(event);
    }
};
