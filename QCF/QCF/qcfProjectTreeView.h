#pragma once
#include <QDrag>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPersistentModelIndex>
#include <QTreeView>

// Project tree. Stations (and sections within their stack) can be dragged
// to another place in the same list; the view only reports the move
// (moveRequested), the window changes the model.
class qcfProjectTreeView : public QTreeView
{
    Q_OBJECT

public:
    explicit qcfProjectTreeView(QWidget* parent = nullptr)
        : QTreeView(parent)
    {
        setDragEnabled(true);
        setAcceptDrops(true);
        viewport()->setAcceptDrops(true);
        setDragDropMode(QAbstractItemView::DragDrop);
        setDropIndicatorShown(false);   // drawn here
    }

    // Stations (depth 1) and sections (depth 3) can be moved.
    static bool IsMovable(const QModelIndex& index)
    {
        int depth = 0;
        for (QModelIndex i = index; i.parent().isValid(); i = i.parent())
            ++depth;
        return index.isValid() && (depth == 1 || depth == 3);
    }

signals:
    // Move source to row insertRow of its parent (counted before the move).
    void moveRequested(const QModelIndex& source, int insertRow);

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

    void startDrag(Qt::DropActions) override
    {
        const QModelIndex source = currentIndex();
        if (!IsMovable(source))
            return;
        m_dragSource = QPersistentModelIndex(source);
        auto* drag = new QDrag(this);
        auto* mime = new QMimeData;
        mime->setData(MimeType(), QByteArray());
        drag->setMimeData(mime);
        // The model is changed in moveRequested, never by the drag itself.
        drag->exec(Qt::MoveAction);
        m_dragSource = QPersistentModelIndex();
        m_indicator = QRect();
        viewport()->update();
    }

    void dragEnterEvent(QDragEnterEvent* event) override
    {
        if (event->mimeData()->hasFormat(MimeType()) && m_dragSource.isValid())
            event->acceptProposedAction();
        else
            event->ignore();
    }

    void dragMoveEvent(QDragMoveEvent* event) override
    {
        int row = -1;
        if (!event->mimeData()->hasFormat(MimeType()) || !DropRow(event->position().toPoint(), row))
        {
            m_indicator = QRect();
            viewport()->update();
            event->ignore();
            return;
        }
        event->setDropAction(Qt::MoveAction);
        event->accept();
        viewport()->update();
    }

    void dragLeaveEvent(QDragLeaveEvent* event) override
    {
        m_indicator = QRect();
        viewport()->update();
        QTreeView::dragLeaveEvent(event);
    }

    void dropEvent(QDropEvent* event) override
    {
        int row = -1;
        const QModelIndex source = m_dragSource;
        const bool ok = event->mimeData()->hasFormat(MimeType()) && DropRow(event->position().toPoint(), row);
        m_indicator = QRect();
        viewport()->update();
        // Nothing for the drag to remove.
        event->setDropAction(Qt::IgnoreAction);
        event->accept();
        if (ok)
            emit moveRequested(source, row);
    }

    void paintEvent(QPaintEvent* event) override
    {
        QTreeView::paintEvent(event);
        if (m_indicator.isNull())
            return;
        QPainter painter(viewport());
        painter.setPen(QPen(palette().highlight().color(), 2));
        painter.drawLine(m_indicator.topLeft(), m_indicator.topRight());
    }

private:
    static QString MimeType() { return QStringLiteral("application/x-qcf-tree-move"); }

    // Insert row under the source's parent for a drop at pos; false if the
    // place is not in the source's own list. Sets the indicator line.
    bool DropRow(const QPoint& pos, int& row)
    {
        const QModelIndex source = m_dragSource;
        if (!source.isValid())
            return false;
        QModelIndex target = indexAt(pos);
        // Over a child of a sibling (e.g. a section of another station
        // while moving a station): its ancestor in the source's list.
        while (target.isValid() && target.parent() != source.parent())
            target = target.parent();
        if (!target.isValid())
            return false;
        const QRect rect = visualRect(target);
        const bool below = pos.y() > rect.center().y();
        row = target.row() + (below ? 1 : 0);
        if (row == source.row() || row == source.row() + 1)
        {
            m_indicator = QRect();
            return false;   // stays where it is
        }
        const int y = below ? rect.bottom() : rect.top();
        m_indicator = QRect(QPoint(rect.left(), y), QPoint(viewport()->width(), y));
        return true;
    }

    QPersistentModelIndex m_dragSource;
    QRect m_indicator;
};
