#pragma once
#include <QDrag>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPersistentModelIndex>
#include <QTreeView>

// Project tree. Stations can be dragged to another place in the station
// list; sections to any place of any stack (work piece, punch, die) of any
// station, copied with Ctrl. The view only reports it (moveRequested), the
// window changes the model.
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
    // Move (or copy) source to row insertRow of targetParent; the row is
    // counted while the source is still in place.
    void moveRequested(const QModelIndex& source, const QModelIndex& targetParent, int insertRow, bool copy);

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
        drag->exec(Qt::MoveAction | Qt::CopyAction, Qt::MoveAction);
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
        QModelIndex parent;
        const bool copy = IsCopy(event->modifiers());
        if (!event->mimeData()->hasFormat(MimeType()) || !DropRow(event->position().toPoint(), copy, parent, row))
        {
            m_indicator = QRect();
            viewport()->update();
            event->ignore();
            return;
        }
        event->setDropAction(copy ? Qt::CopyAction : Qt::MoveAction);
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
        QModelIndex parent;
        const QModelIndex source = m_dragSource;
        const bool copy = IsCopy(event->modifiers());
        const bool ok = event->mimeData()->hasFormat(MimeType()) && DropRow(event->position().toPoint(), copy, parent, row);
        m_indicator = QRect();
        viewport()->update();
        // Nothing for the drag to remove.
        event->setDropAction(Qt::IgnoreAction);
        event->accept();
        if (ok)
            emit moveRequested(source, parent, row, copy);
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

    static int Depth(const QModelIndex& index)
    {
        int depth = 0;
        for (QModelIndex i = index; i.parent().isValid(); i = i.parent())
            ++depth;
        return depth;
    }

    // Ctrl copies a section (stations are only moved).
    bool IsCopy(Qt::KeyboardModifiers modifiers) const
    {
        return (modifiers & Qt::ControlModifier) && Depth(m_dragSource) == 3;
    }

    // Where a drop at pos goes: the parent and the insert row; false if
    // the source cannot go there. Sets the indicator line.
    bool DropRow(const QPoint& pos, bool copy, QModelIndex& parent, int& row)
    {
        m_indicator = QRect();
        const QModelIndex source = m_dragSource;
        if (!source.isValid())
            return false;
        QModelIndex target = indexAt(pos);
        if (!target.isValid())
            return false;

        if (Depth(source) == 1)
        {
            // A station: among the stations, also when over its children.
            while (target.isValid() && target.parent() != source.parent())
                target = target.parent();
            if (!target.isValid())
                return false;
        }
        else
        {
            // A section: onto a stack (to its end) or next to a section.
            const int depth = Depth(target);
            if (depth == 2)
            {
                parent = target;
                row = model()->rowCount(target);
                const QRect rect = visualRect(target);
                m_indicator = QRect(QPoint(rect.left() + indentation(), rect.bottom()),
                                    QPoint(viewport()->width(), rect.bottom()));
                return copy || parent != source.parent() || row - 1 != source.row();
            }
            if (depth != 3)
                return false;
        }

        parent = target.parent();
        const QRect rect = visualRect(target);
        const bool below = pos.y() > rect.center().y();
        row = target.row() + (below ? 1 : 0);
        if (!copy && parent == source.parent() && (row == source.row() || row == source.row() + 1))
            return false;   // stays where it is
        const int y = below ? rect.bottom() : rect.top();
        m_indicator = QRect(QPoint(rect.left(), y), QPoint(viewport()->width(), y));
        return true;
    }

    QPersistentModelIndex m_dragSource;
    QRect m_indicator;
};
