#include "qcfProjectWindow.h"
#include "qcfMatchVolumeDialog.h"
#include "qcfSectionFactory.h"
#include "qcfSectionGroupViewModel.h"

#include <QDockWidget>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeView>
#include <QTimer>

#include <qttreepropertybrowser.h>
#include <qtvariantproperty.h>

#include <utility>
#include <algorithm>
#include <functional>
#include "qcfProjectSerializer.h"
#include <QDockWidget>
#include "qcfVolumeCharts.h"
#include <cmath>

#include <gp_Pnt.hxx>

#include "qcfSectionViewModel.h"
#include "qcfStationViewModel.h"


qcfProjectWindow::qcfProjectWindow(QWidget* parent)
    : QMainWindow(parent)
{
    // Lives inside a tab: never a window of its own (QMainWindow sets
    // Qt::Window by default).
    setWindowFlags(Qt::Widget);
    setWindowTitle("Project");

    m_viewer = new qcfViewer(this);

    setCentralWidget(m_viewer);

    // The left docks (tree, properties) run down to the bottom.
    setCorner(Qt::BottomLeftCorner, Qt::LeftDockWidgetArea);
    setCorner(Qt::BottomRightCorner, Qt::RightDockWidgetArea);
    createDockWidgets();

    // Clicking next to the parts drops the selection and its highlight.
    connect(m_viewer, &qcfViewer::emptySpaceClicked, this, [this]()
    {
        if (projectTree->selectionModel())
            projectTree->selectionModel()->clearSelection();
    });
    // Clicking a part selects its section in the tree.
    connect(m_viewer, &qcfViewer::geometryClicked, this, &qcfProjectWindow::SelectAt);
    // Handles of the selected section and the value box.
    connect(m_viewer, &qcfViewer::handlePressed, this, &qcfProjectWindow::OnHandlePressed);
    connect(m_viewer, &qcfViewer::handleDragged, this, &qcfProjectWindow::OnHandleDragged);
    connect(m_viewer, &qcfViewer::handleReleased, this, &qcfProjectWindow::OnHandleReleased);
    connect(m_viewer, &qcfViewer::valueEntered, this, [this](double value)
    {
        if (m_handleActive)
            ApplyHandleValue(value, true);
    });
	m_userActionController = std::make_unique<UserActionController>();

    // Adding or deleting from the context menu changes heights and volumes.
    connect(
        m_userActionController.get(),
        &UserActionController::ProjectChanged,
        this,
        &qcfProjectWindow::RefreshPropertyValues
    );
    // Volumes change with every edit: redraw the charts after the edit,
    // and see whether the project now differs from the saved one.
    connect(m_userActionController.get(), &UserActionController::MatchVolumeRequested,
        this, &qcfProjectWindow::MatchVolume, Qt::QueuedConnection);
    connect(m_userActionController.get(), &UserActionController::ProjectChanged, this, [this]()
    {
        QTimer::singleShot(0, this, &qcfProjectWindow::UpdateCharts);
        QTimer::singleShot(0, this, &qcfProjectWindow::UpdateModified);
    });
}

QList<QAction*> qcfProjectWindow::PanelActions() const
{
    QList<QAction*> actions;
    for (QDockWidget* dock : findChildren<QDockWidget*>())
    {
        if (dock != m_chartsDock)
            actions << dock->toggleViewAction();
    }
    return actions;
}

void qcfProjectWindow::MarkSaved()
{
    m_savedState = m_project ? qcfProjectSerializer::ToJson(*m_project) : QByteArray();
    if (m_modified)
    {
        m_modified = false;
        emit modifiedChanged(false);
    }
}

void qcfProjectWindow::Undo()
{
    if (m_undo.empty() || m_dragging)
        return;
    m_redo.push_back(m_current);
    m_current = m_undo.back();
    m_undo.pop_back();
    RestoreState(m_current);
}

void qcfProjectWindow::Redo()
{
    if (m_redo.empty() || m_dragging)
        return;
    m_undo.push_back(m_current);
    m_current = m_redo.back();
    m_redo.pop_back();
    RestoreState(m_current);
}

void qcfProjectWindow::RestoreState(const QByteArray& state)
{
    std::shared_ptr<qcfProject> restored = qcfProjectSerializer::FromJson(state);
    if (!restored || !m_project)
        return;

    // Remember which rows were selected (as row paths) and the expanded
    // state is simply "all expanded".
    std::vector<std::vector<int>> selectedPaths;
    for (const QModelIndex& index : projectTree->selectionModel()->selectedRows())
    {
        std::vector<int> path;
        for (QModelIndex i = index; i.isValid(); i = i.parent())
            path.insert(path.begin(), i.row());
        selectedPaths.push_back(path);
    }

    projectTree->selectionModel()->clearSelection();
    m_userActionController->GetSelectedItems().clear();
    m_handleActive = false;
    m_viewer->HideValue();

    m_project->AssignFrom(*restored);

    // New tree for the restored project.
    m_treeModel->removeRow(0);
    m_projectItem = new qcfProjectViewModel(m_project);
    m_userActionController->SetProject(m_projectItem);
    m_treeModel->appendRow(m_projectItem);
    projectTree->expandAll();

    m_userActionController->UpdateGeometry(false);
    // The state as the serializer writes it, so the change check that
    // follows finds nothing new.
    m_current = qcfProjectSerializer::ToJson(*m_project);

    for (const std::vector<int>& path : selectedPaths)
    {
        QModelIndex index;
        for (int row : path)
            index = m_treeModel->index(row, 0, index);
        if (index.isValid())
            projectTree->selectionModel()->select(index, QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
    ShowProperties();
    UpdateModified();
    emit undoStateChanged();
    emit selectionStateChanged();
}

void qcfProjectWindow::UpdateModified()
{
    // A new state: the one before it goes on the undo stack.
    const QByteArray state = m_project ? qcfProjectSerializer::ToJson(*m_project) : QByteArray();
    if (!m_dragging && state != m_current)
    {
        if (!m_current.isEmpty())
        {
            m_undo.push_back(m_current);
            if (m_undo.size() > 200)
                m_undo.erase(m_undo.begin());
        }
        m_redo.clear();
        m_current = state;
        emit undoStateChanged();
    }

    // Compare with the saved state: undoing a change clears it, and view
    // settings (section view, colours) never count.
    const bool modified = m_project && state != m_savedState;
    if (modified != m_modified)
    {
        m_modified = modified;
        emit modifiedChanged(modified);
    }
}

void qcfProjectWindow::UpdateCharts()
{
    if (m_charts && m_chartsDock && m_chartsDock->isVisible())
        m_charts->Update(m_project.get());
}

void qcfProjectWindow::SetChartsVisible(bool on)
{
    if (!m_chartsDock || m_chartsDock->isVisible() == on)
        return;

    // The charts take their width from the viewer, not from the left docks.
    QList<QDockWidget*> leftDocks;
    QList<int> widths;
    for (QDockWidget* dock : findChildren<QDockWidget*>())
    {
        if (dock->isVisible() && dockWidgetArea(dock) == Qt::LeftDockWidgetArea)
        {
            leftDocks << dock;
            widths << dock->width();
        }
    }
    m_chartsDock->setVisible(on);
    if (!leftDocks.isEmpty())
        resizeDocks(leftDocks, widths, Qt::Horizontal);
    if (on)
    {
        resizeDocks({ m_chartsDock }, { 320 }, Qt::Horizontal);
        UpdateCharts();
    }
}

qcfProjectWindow::~qcfProjectWindow()
{
    // The tree model (and with it every item) is deleted with this window;
    // stop listening to its selection first.
    if (projectTree && projectTree->selectionModel())
    {
        projectTree->selectionModel()->disconnect(this);
    }
}

void qcfProjectWindow::onTreeSelectionChanged(
    const QItemSelection& selected,
    const QItemSelection& deselected)
{
    Q_UNUSED(selected);
    Q_UNUSED(deselected);

    m_userActionController->GetSelectedItems().clear();
    m_handleActive = false;
    m_viewer->HideValue();

    const QModelIndexList indexes = projectTree->selectionModel()->selectedIndexes();

    // QStandardItemModel kullandığınızı varsayarsak:
    auto* model = qobject_cast<QStandardItemModel*>(projectTree->model());
    if (!model)
        return;

    for (const QModelIndex& index : indexes)
    {
        if (!index.isValid())
            continue;

        // TreeView'larda her satır için birden fazla kolon seçildiyse 
        // mükerrer kayıt eklememek için sadece 0. kolonu baz alın
        if (index.column() != 0)
            continue;

        // QModelIndex'ten doğru QStandardItem'ı çekin
        QStandardItem* rawItem = model->itemFromIndex(index);

        // Güvenli dönüşüm (dynamic_cast kullanımı vtable hatasını engeller)
        auto* item = dynamic_cast<qcfViewItem*>(rawItem);
        if (item)
        {
            m_userActionController->GetSelectedItems().push_back(item);
        }
    }

    m_userActionController->UpdateHighlight();
    ShowProperties();
    emit selectionStateChanged();
}

bool qcfProjectWindow::SelectedTransfer(qcfTransferType& transfer, bool& mixed) const
{
    bool found = false;
    mixed = false;
    for (qcfViewItem* item : m_userActionController->GetSelectedItems())
    {
        auto* stationItem = dynamic_cast<qcfStationViewModel*>(item);
        if (!stationItem || !stationItem->Station())
            continue;
        const qcfTransferType type = stationItem->Station()->Transfer();
        if (found && type != transfer)
            mixed = true;
        transfer = type;
        found = true;
    }
    return found;
}

void qcfProjectWindow::RenumberStations()
{
    if (!m_project->RenumberStations())
        return;
    // Tree texts follow the model.
    for (QStandardItem* root = m_treeModel->invisibleRootItem(); root; root = nullptr)
    {
        std::function<void(QStandardItem*)> visit = [&](QStandardItem* item)
        {
            for (int i = 0; i < item->rowCount(); ++i)
            {
                QStandardItem* child = item->child(i);
                if (auto* stationItem = dynamic_cast<qcfStationViewModel*>(child))
                    stationItem->setText(QString::fromStdString(stationItem->Station()->Name()));
                else if (child)
                    visit(child);
            }
        };
        visit(root);
    }
    m_userActionController->UpdateGeometry(false);
    RefreshPropertyValues();
}

bool qcfProjectWindow::CanMoveSelected(int delta) const
{
    const auto& items = m_userActionController->GetSelectedItems();
    if (items.size() != 1 || !items[0] || !items[0]->parent())
        return false;
    if (!dynamic_cast<qcfStationViewModel*>(items[0]) && !dynamic_cast<qcfSectionViewModel*>(items[0]))
        return false;
    const int row = items[0]->row() + delta;
    return row >= 0 && row < items[0]->parent()->rowCount();
}

void qcfProjectWindow::MoveSelected(int delta)
{
    if (!CanMoveSelected(delta))
        return;
    qcfViewItem* item = m_userActionController->GetSelectedItems()[0];
    MoveRow(item, item->row() + delta);
}

bool qcfProjectWindow::MoveRow(QStandardItem* item, int newRow)
{
    QStandardItem* parent = item ? item->parent() : nullptr;
    if (!parent)
        return false;
    const int oldRow = item->row();
    if (newRow < 0 || newRow >= parent->rowCount() || newRow == oldRow)
        return false;

    // The model first; the tree follows.
    if (auto* stationItem = dynamic_cast<qcfStationViewModel*>(item))
    {
        if (!m_project->MoveStation(stationItem->Station().get(), newRow))
            return false;
    }
    else if (auto* sectionItem = dynamic_cast<qcfSectionViewModel*>(item))
    {
        auto station = sectionItem->Station();
        if (!station || !station->MoveSection(sectionItem->Section().get(), newRow))
            return false;
    }
    else
    {
        return false;
    }

    projectTree->selectionModel()->clearSelection();
    const QList<QStandardItem*> row = parent->takeRow(oldRow);
    parent->insertRow(newRow, row);
    const QModelIndex index = row.first()->index();
    projectTree->expandRecursively(index);
    projectTree->selectionModel()->setCurrentIndex(index,
        QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);

    m_userActionController->UpdateGeometry(false);
    ShowProperties();
    emit selectionStateChanged();
    return true;
}

bool qcfProjectWindow::MoveSectionTo(QStandardItem* item, QStandardItem* targetGroup, int row, bool copy)
{
    auto* sectionItem = dynamic_cast<qcfSectionViewModel*>(item);
    auto* group = dynamic_cast<qcfSectionGroupViewModel*>(targetGroup);
    if (!sectionItem || !group || !sectionItem->Section() || !sectionItem->parent())
        return false;
    std::shared_ptr<qcfStation> from = sectionItem->Station();
    std::shared_ptr<qcfStation> to = group->Station();
    if (!from || !to)
        return false;

    std::shared_ptr<qcfSection> section = sectionItem->Section();
    QStandardItem* sourceParent = sectionItem->parent();
    const int sourceRow = sectionItem->row();
    if (copy)
    {
        section = qcfSectionFactory::Clone(*section);
        if (!section)
            return false;
    }
    else
    {
        // Same stack, row after the source: one less once it is out.
        if (sourceParent == targetGroup && row > sourceRow)
            --row;
        from->RemoveSection(section.get());
    }

    // The model first; the tree follows (a new item: it knows its
    // station and stack).
    projectTree->selectionModel()->clearSelection();
    to->InsertSection(section, group->Role(), row);
    if (!copy)
        qDeleteAll(sourceParent->takeRow(sourceRow));
    row = std::clamp(row, 0, targetGroup->rowCount());
    auto* newItem = new qcfSectionViewModel(section, to, group->Role());
    targetGroup->insertRow(row, newItem);
    projectTree->expand(targetGroup->index());
    projectTree->selectionModel()->setCurrentIndex(newItem->index(),
        QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);

    m_userActionController->UpdateGeometry(false);
    ShowProperties();
    emit selectionStateChanged();
    return true;
}

void qcfProjectWindow::DropItems(const QList<QStandardItem*>& items, QStandardItem* target, int insertRow, bool copy)
{
    projectTree->selectionModel()->clearSelection();
    QList<QStandardItem*> placed;

    if (dynamic_cast<qcfStationViewModel*>(items.first()))
    {
        // Stations: taken out and put back together at the drop place.
        std::vector<std::shared_ptr<qcfStation>> stations;
        int before = 0;   // dragged stations above the drop place
        for (QStandardItem* item : items)
        {
            auto* stationItem = dynamic_cast<qcfStationViewModel*>(item);
            if (!stationItem || item->parent() != target)
                return;
            stations.push_back(stationItem->Station());
            before += item->row() < insertRow ? 1 : 0;
        }
        const int start = insertRow - before;
        QList<int> oldRows;
        for (QStandardItem* item : items)
            oldRows << item->row();
        std::sort(oldRows.begin(), oldRows.end(), std::greater<int>());
        std::vector<QList<QStandardItem*>> taken;
        for (int row : oldRows)
            taken.push_back(target->takeRow(row));
        std::reverse(taken.begin(), taken.end());   // tree order again
        // The model: the final order (the others, with the dragged block
        // at start), then each station to its index in turn.
        std::vector<std::shared_ptr<qcfStation>> order;
        for (const auto& station : m_project->Stations())
            if (std::find(stations.begin(), stations.end(), station) == stations.end())
                order.push_back(station);
        order.insert(order.begin() + std::clamp(start, 0, static_cast<int>(order.size())), stations.begin(), stations.end());
        for (size_t i = 0; i < order.size(); ++i)
            m_project->MoveStation(order[i].get(), static_cast<int>(i));
        for (size_t i = 0; i < taken.size(); ++i)
        {
            target->insertRow(start + static_cast<int>(i), taken[i]);
            placed << taken[i].first();
        }
    }
    else
    {
        auto* group = dynamic_cast<qcfSectionGroupViewModel*>(target);
        std::shared_ptr<qcfStation> to = group ? group->Station() : nullptr;
        if (!to)
            return;
        struct Source { std::shared_ptr<qcfSection> section; std::shared_ptr<qcfStation> station; QStandardItem* parent; int row; };
        std::vector<Source> sources;
        int before = 0;
        for (QStandardItem* item : items)
        {
            auto* sectionItem = dynamic_cast<qcfSectionViewModel*>(item);
            if (!sectionItem || !sectionItem->Section() || !sectionItem->Station() || !item->parent())
                return;
            sources.push_back({ sectionItem->Section(), sectionItem->Station(), item->parent(), item->row() });
            before += (!copy && item->parent() == target && item->row() < insertRow) ? 1 : 0;
        }
        int row = insertRow - before;
        if (!copy)
        {
            // Out of their stacks, bottom rows first so the others stay put.
            std::vector<Source> byRow = sources;
            std::sort(byRow.begin(), byRow.end(), [](const Source& a, const Source& b)
            {
                return a.parent != b.parent ? a.parent < b.parent : a.row > b.row;
            });
            for (const Source& s : byRow)
            {
                s.station->RemoveSection(s.section.get());
                qDeleteAll(s.parent->takeRow(s.row));
            }
        }
        row = std::clamp(row, 0, target->rowCount());
        for (const Source& s : sources)
        {
            std::shared_ptr<qcfSection> section = copy ? qcfSectionFactory::Clone(*s.section) : s.section;
            if (!section)
                continue;
            to->InsertSection(section, group->Role(), row);
            auto* newItem = new qcfSectionViewModel(section, to, group->Role());
            target->insertRow(row, newItem);
            placed << newItem;
            ++row;
        }
        projectTree->expand(target->index());
    }

    // The moved (or new) items are the selection.
    for (QStandardItem* item : placed)
    {
        projectTree->expandRecursively(item->index());
        projectTree->selectionModel()->select(item->index(),
            QItemSelectionModel::Select | QItemSelectionModel::Rows);
    }
    if (!placed.isEmpty())
        projectTree->selectionModel()->setCurrentIndex(placed.first()->index(), QItemSelectionModel::NoUpdate);

    m_userActionController->UpdateGeometry(false);
    ShowProperties();
    emit selectionStateChanged();
}

void qcfProjectWindow::SetSelectedTransfer(qcfTransferType transfer)
{
    bool changed = false;
    for (qcfViewItem* item : m_userActionController->GetSelectedItems())
    {
        auto* stationItem = dynamic_cast<qcfStationViewModel*>(item);
        if (!stationItem || !stationItem->Station() || stationItem->Station()->Transfer() == transfer)
            continue;
        stationItem->Station()->SetTransfer(transfer);
        changed = true;
    }
    if (!changed)
        return;
    // Redraws the arrows; the property grid and the ribbon follow.
    m_userActionController->UpdateGeometry(false);
    RefreshPropertyValues();
    emit selectionStateChanged();
}

qcfViewItem* qcfProjectWindow::PropertyItem() const
{
    if (!m_propertyIndex.isValid() || !m_treeModel)
        return nullptr;

    return dynamic_cast<qcfViewItem*>(m_treeModel->itemFromIndex(m_propertyIndex));
}

void qcfProjectWindow::SelectAt(double x, double y, double z, bool addToSelection)
{
    if (!m_project || !m_treeModel || !projectTree->selectionModel())
        return;

    // The displayed surfaces are facets of the true ones.
    const double tolerance = std::max(0.05, m_viewer->ViewManager()->SceneSize() * 0.002);
    std::shared_ptr<qcfStation> station;
    std::shared_ptr<qcfSection> section = m_project->SectionAt(gp_Pnt(x, y, z), tolerance, &station);

    // Find the tree item of the section, else of the station.
    QStandardItem* found = nullptr;
    std::function<void(QStandardItem*)> search = [&](QStandardItem* item)
    {
        for (int row = 0; row < item->rowCount() && !found; ++row)
        {
            QStandardItem* child = item->child(row);
            if (auto* sectionItem = dynamic_cast<qcfSectionViewModel*>(child))
            {
                if (section && sectionItem->Section() == section)
                    found = child;
            }
            search(child);
        }
    };
    search(m_projectItem);
    if (!found && station)
    {
        for (int row = 0; row < m_projectItem->rowCount() && !found; ++row)
        {
            auto* stationItem = dynamic_cast<qcfStationViewModel*>(m_projectItem->child(row));
            if (stationItem && stationItem->Station() == station)
                found = stationItem;
        }
    }
    if (!found)
        return;

    const QModelIndex index = found->index();
    projectTree->scrollTo(index);
    projectTree->selectionModel()->select(index,
        addToSelection ? QItemSelectionModel::Toggle : QItemSelectionModel::ClearAndSelect);
    projectTree->selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
}

bool qcfProjectWindow::HandleParameter(qcfSectionParameter& parameter) const
{
    auto* item = dynamic_cast<qcfSectionViewModel*>(PropertyItem());
    if (!item || !item->Section())
        return false;
    for (const qcfSectionParameter& p : item->Section()->Parameters())
    {
        if (p.key == m_handle.key)
        {
            parameter = p;
            return true;
        }
    }
    return false;
}

void qcfProjectWindow::OnHandlePressed(int index)
{
    auto* item = dynamic_cast<qcfSectionViewModel*>(PropertyItem());
    m_handleActive = false;
    if (!item || !item->Section())
        return;
    const std::vector<qcfSectionHandle> handles = item->Section()->Handles();
    if (index < 0 || index >= static_cast<int>(handles.size()))
        return;
    m_handle = handles[index];
    m_handleActive = true;
    m_dragging = true;

    qcfSectionParameter parameter;
    if (HandleParameter(parameter))
        m_viewer->ShowValue(QString::fromStdString(parameter.name), parameter.value,
            parameter.isLength ? 2 : 1, false);
}

void qcfProjectWindow::OnHandleDragged(int index, double offset)
{
    Q_UNUSED(index);
    if (!m_handleActive || !m_handle.value)
        return;
    m_pendingValue = m_handle.value(offset);
    // Mouse moves come faster than the parts are rebuilt: apply the last.
    if (m_applyQueued)
        return;
    m_applyQueued = true;
    QTimer::singleShot(0, this, [this]()
    {
        if (!m_applyQueued)
            return; // applied on release already
        m_applyQueued = false;
        if (m_handleActive)
            ApplyHandleValue(m_pendingValue, false);
    });
}

void qcfProjectWindow::OnHandleReleased(int index)
{
    Q_UNUSED(index);
    if (m_dragging)
    {
        m_dragging = false;
        // Apply a value still waiting, then everything else.
        if (m_applyQueued && m_handleActive)
        {
            m_applyQueued = false;
            ApplyHandleValue(m_pendingValue, false);
        }
        m_userActionController->UpdateGeometry(false);
    }
    qcfSectionParameter parameter;
    if (m_handleActive && HandleParameter(parameter))
    {
        // Open for typing an exact value.
        m_viewer->ShowValue(QString::fromStdString(parameter.name), parameter.value,
            parameter.isLength ? 2 : 1, true);
    }
}

void qcfProjectWindow::ApplyHandleValue(double value, bool focusBox)
{
    qcfViewItem* item = PropertyItem();
    qcfSectionParameter parameter;
    if (!item || !HandleParameter(parameter))
        return;

    // Round while dragging (0.01 mm, 0.1°), keep within the limits.
    if (!focusBox)
    {
        const double step = parameter.isLength ? 0.01 : 0.1;
        value = std::round(value / step) * step;
    }
    value = std::clamp(value, parameter.minimum, parameter.maximum);

    if (std::abs(value - parameter.value) > 1e-12 && item->SetProperty(m_handle.key, value))
    {
        // While dragging only the edited station is rebuilt; the rest
        // (labels, top views, charts) follows on release.
        auto* sectionItem = dynamic_cast<qcfSectionViewModel*>(item);
        std::shared_ptr<qcfStation> station = sectionItem ? sectionItem->Station() : nullptr;
        if (m_dragging && station)
            m_userActionController->UpdateStation(station.get());
        else
            m_userActionController->UpdateGeometry(false);
    }
    RefreshPropertyValues();

    if (HandleParameter(parameter))
        m_viewer->ShowValue(QString::fromStdString(parameter.name), parameter.value,
            parameter.isLength ? 2 : 1, focusBox);
}

void qcfProjectWindow::ShowProperties()
{
    m_propertyUpdating = true;
    m_propertyBrowser->clear();
    m_propertyManager->clear();
    m_propertyKeys.clear();
    m_propertyIndex = QPersistentModelIndex();
    m_propertyIndexes.clear();

    const auto& selected = m_userActionController->GetSelectedItems();
    if (selected.empty())
    {
        m_propertyUpdating = false;
        return;
    }
    if (selected.size() == 1)
        m_propertyIndex = QPersistentModelIndex(selected.front()->index());
    else
        for (qcfViewItem* item : selected)
            if (item)
                m_propertyIndexes << QPersistentModelIndex(item->index());

    std::set<std::string> mixed;
    const qcfPropertyList rows = PropertyRows(mixed);
    m_propertyMixed = mixed;

    // Groups keep the order in which the item lists them.
    std::vector<std::pair<QString, QtProperty*>> groups;
    for (const qcfProperty& row : rows)
    {
        QtProperty* group = nullptr;
        for (const auto& entry : groups)
        {
            if (entry.first == row.group)
                group = entry.second;
        }
        if (!group)
        {
            group = m_propertyManager->addProperty(QtVariantPropertyManager::groupTypeId(), row.group);
            m_propertyBrowser->addProperty(group);
            groups.emplace_back(row.group, group);
        }

        QtVariantProperty* property = nullptr;
        if (!row.choices.isEmpty())
        {
            property = m_propertyManager->addProperty(QtVariantPropertyManager::enumTypeId(), row.name);
            property->setAttribute(QLatin1String("enumNames"), row.choices);
            property->setValue(row.value.toInt());
        }
        else if (row.editable && row.value.typeId() == QMetaType::Bool)
        {
            property = m_propertyManager->addProperty(QMetaType::Bool, row.name);
            property->setValue(row.value);
        }
        else if (row.editable && row.value.typeId() == QMetaType::Double)
        {
            property = m_propertyManager->addProperty(QMetaType::Double, row.name);
            property->setAttribute(QLatin1String("minimum"), row.minimum);
            property->setAttribute(QLatin1String("maximum"), row.maximum);
            property->setAttribute(QLatin1String("decimals"), row.decimals);
            property->setAttribute(QLatin1String("singleStep"), row.step);
            property->setValue(row.value);
        }
        else
        {
            // Read-only numbers are shown as formatted text.
            property = m_propertyManager->addProperty(QMetaType::QString, row.name);
            property->setValue(row.value.typeId() == QMetaType::Double
                ? QString::number(row.value.toDouble(), 'f', row.decimals)
                : row.value.toString());
        }

        // This QtPropertyBrowser build has no "readOnly" attribute.
        property->setEnabled(row.editable);
        if (mixed.count(row.key))
        {
            // The selected items differ here: the first one's value is
            // shown, an edit sets all of them.
            property->setPropertyName(row.name + QString::fromUtf8("  \xE2\x89\xA0"));
            property->setToolTip("The selected items have different values; a new value is set on all of them.");
            if (!row.editable)
                property->setValue(QString::fromUtf8("\xE2\x80\x94"));
        }
        m_propertyKeys[property] = row.key;
        group->addSubProperty(property);
    }

    for (QtBrowserItem* browserItem : m_propertyBrowser->topLevelItems())
        m_propertyBrowser->setExpanded(browserItem, true);

    m_propertyUpdating = false;
}

std::vector<qcfViewItem*> qcfProjectWindow::PropertyItems() const
{
    std::vector<qcfViewItem*> items;
    if (!m_treeModel)
        return items;
    if (qcfViewItem* item = PropertyItem())
        items.push_back(item);
    for (const QPersistentModelIndex& index : m_propertyIndexes)
    {
        if (!index.isValid())
            continue;
        if (auto* item = dynamic_cast<qcfViewItem*>(m_treeModel->itemFromIndex(index)))
            items.push_back(item);
    }
    return items;
}

qcfPropertyList qcfProjectWindow::PropertyRows(std::set<std::string>& mixed) const
{
    mixed.clear();
    const std::vector<qcfViewItem*> items = PropertyItems();
    if (items.empty())
        return {};
    qcfPropertyList rows = items.front()->Properties();
    if (items.size() == 1)
        return rows;

    // Several items: the rows every item has (same key, label and kind);
    // names stay per item.
    std::vector<qcfPropertyList> others;
    for (size_t i = 1; i < items.size(); ++i)
        others.push_back(items[i]->Properties());
    qcfPropertyList common;
    for (const qcfProperty& row : rows)
    {
        if (row.key == "name")
            continue;
        bool everywhere = true;
        bool same = true;
        for (const qcfPropertyList& list : others)
        {
            const auto it = std::find_if(list.begin(), list.end(), [&row](const qcfProperty& other)
            {
                return other.key == row.key && other.name == row.name && other.choices == row.choices &&
                       other.editable == row.editable && other.value.typeId() == row.value.typeId();
            });
            if (it == list.end())
            {
                everywhere = false;
                break;
            }
            same = same && it->value == row.value;
        }
        if (!everywhere)
            continue;
        if (!same)
            mixed.insert(row.key);
        common.push_back(row);
    }
    return common;
}

void qcfProjectWindow::QueueShowProperties()
{
    if (m_showPropertiesQueued)
        return;
    m_showPropertiesQueued = true;
    QTimer::singleShot(0, this, [this]()
    {
        m_showPropertiesQueued = false;
        ShowProperties();
    });
}

void qcfProjectWindow::RefreshPropertyValues()
{
    // Never rebuild the grid here directly: this runs while a grid editor
    // is still sending its value (Enter), and deleting it then crashes.
    if (PropertyItems().empty())
    {
        if (!m_propertyKeys.empty())
            QueueShowProperties();
        return;
    }

    std::set<std::string> mixed;
    const qcfPropertyList rows = PropertyRows(mixed);
    if (mixed != m_propertyMixed)
    {
        QueueShowProperties();
        return;
    }

    // Other rows (a row appeared, or the section changed type): build the
    // grid again.
    bool sameRows = rows.size() == m_propertyKeys.size();
    for (const qcfProperty& row : rows)
    {
        bool found = false;
        for (const auto& entry : m_propertyKeys)
            found = found || entry.second == row.key;
        sameRows = sameRows && found;
    }
    if (!sameRows)
    {
        QueueShowProperties();
        return;
    }

    m_propertyUpdating = true;
    for (const auto& [property, key] : m_propertyKeys)
    {
        for (const qcfProperty& row : rows)
        {
            if (row.key != key)
                continue;

            auto* variant = m_propertyManager->variantProperty(property);
            if (!variant)
                break;

            if (mixed.count(key) && !row.editable)
                variant->setValue(QString::fromUtf8("â"));
            else if (variant->propertyType() == QMetaType::QString && row.value.typeId() == QMetaType::Double)
                variant->setValue(QString::number(row.value.toDouble(), 'f', row.decimals));
            else
                variant->setValue(row.value);
            break;
        }
    }
    m_propertyUpdating = false;
}

void qcfProjectWindow::onPropertyValueChanged(QtProperty* property, const QVariant& value)
{
    if (m_propertyUpdating)
        return;

    const auto it = m_propertyKeys.find(property);
    const std::vector<qcfViewItem*> items = PropertyItems();
    if (it == m_propertyKeys.end() || items.empty())
        return;

    // One redraw (and one undo step) for all the items.
    bool changed = false;
    for (qcfViewItem* item : items)
        changed = item->SetProperty(it->second, value) || changed;
    if (changed)
    {
        // Keep the camera where the user put it while editing.
        m_userActionController->UpdateGeometry(false);
    }

    // Derived rows (volume, positions) change, and a refused value is put
    // back. Deferred: the editor that sent this signal is still running.
    QTimer::singleShot(0, this, &qcfProjectWindow::RefreshPropertyValues);
    QTimer::singleShot(0, this, &qcfProjectWindow::selectionStateChanged);
    QTimer::singleShot(0, this, &qcfProjectWindow::UpdateModified);
}
void qcfProjectWindow::setProjectName(
    const QString& name)
{
    m_projectName = name;

    setWindowTitle(m_projectName);
}

void qcfProjectWindow::setProjectFile(
    const QString& fileName)
{
    m_projectFile = fileName;
}

QString qcfProjectWindow::projectName() const
{
    return m_projectName;
}

QString qcfProjectWindow::projectFile() const
{
    return m_projectFile;
}

void qcfProjectWindow::SetProject(
    std::shared_ptr<qcfProject> project)
{
    if (!project || m_project)
        return;

    m_project = project;
    m_projectItem = new qcfProjectViewModel(m_project);
    m_userActionController->SetProject(m_projectItem);
    m_userActionController->SetViewer(m_viewer);

    m_treeModel = new QStandardItemModel(this);

    m_treeModel->appendRow(m_projectItem);

    projectTree->setModel(m_treeModel);

    // Drag and drop in the tree: the view reports, the window moves.
    connect(projectTree, &qcfProjectTreeView::moveRequested, this,
        [this](const QList<QPersistentModelIndex>& sources, const QModelIndex& targetParent, int insertRow, bool copy)
        {
            QStandardItem* target = m_treeModel->itemFromIndex(targetParent);
            QList<QStandardItem*> items;
            for (const QPersistentModelIndex& index : sources)
                if (QStandardItem* item = index.isValid() ? m_treeModel->itemFromIndex(index) : nullptr)
                    items << item;
            if (items.isEmpty() || !target)
                return;
            if (items.size() > 1)
            {
                DropItems(items, target, insertRow, copy);
                return;
            }
            QStandardItem* item = items.first();
            const QModelIndex source = item->index();
            if (!copy && target == item->parent())
            {
                // Within its own list; insertRow counts the source itself.
                MoveRow(item, insertRow > source.row() ? insertRow - 1 : insertRow);
                return;
            }
            MoveSectionTo(item, target, insertRow, copy);
        });

    auto* selectionModel =
        projectTree->selectionModel();

    Q_UNUSED(selectionModel);

    projectTree->setHeaderHidden(true);

    // Enable Ctrl/Shift multi-selection.
    projectTree->setSelectionMode(
        QAbstractItemView::ExtendedSelection
    );

    projectTree->expandAll();

    // Now the QTreeView has the correct selection model.
    connect(
        projectTree->selectionModel(),
        &QItemSelectionModel::selectionChanged,
        this,
        &qcfProjectWindow::onTreeSelectionChanged
    );

    // Draw the initial station, looking straight at the X-Z plane.
    m_userActionController->UpdateGeometry();
    m_viewer->ViewManager()->FrontView();
    // Start of the undo history.
    m_current = qcfProjectSerializer::ToJson(*m_project);
}

void qcfProjectWindow::SetSectionView(bool on)
{
    auto viewManager = m_viewer->ViewManager();
    if (viewManager->SectionView() == on)
        return;

    viewManager->SetSectionView(on);
    m_userActionController->UpdateGeometry(false);
    // The cut faces look at -Y: turn the camera to them.
    if (on)
        viewManager->FrontView();
}

void qcfProjectWindow::SetShowVolumes(bool on)
{
    auto viewManager = m_viewer->ViewManager();
    if (viewManager->ShowVolumes() == on)
        return;

    viewManager->SetShowVolumes(on);
    m_userActionController->UpdateGeometry(false);
}

void qcfProjectWindow::SetShowDimensions(bool on)
{
    auto viewManager = m_viewer->ViewManager();
    if (viewManager->ShowDimensions() == on)
        return;

    viewManager->SetShowDimensions(on);
    m_userActionController->UpdateGeometry(false);
}

void qcfProjectWindow::AddStation()
{
    m_userActionController->AddStation();
    projectTree->expandAll();
}

void qcfProjectWindow::MatchVolume()
{
    // Slave: the selected station (or the station of a selected item),
    // else station 1; master: station 0.
    const qcfStation* slave = nullptr;
    for (qcfViewItem* item : m_userActionController->GetSelectedItems())
    {
        for (QStandardItem* i = item; i && !slave; i = i->parent())
            if (auto* stationItem = dynamic_cast<qcfStationViewModel*>(i))
                slave = stationItem->Station().get();
        if (slave)
            break;
    }
    const auto& stations = m_project->Stations();
    if (!slave && stations.size() > 1)
        slave = stations[1].get();
    const qcfStation* master = stations.empty() ? nullptr : stations[0].get();
    if (master == slave && stations.size() > 1)
        master = stations[slave == stations[0].get() ? 1 : 0].get();

    qcfMatchVolumeDialog dialog(this, master, slave);
    dialog.exec();
    ClearMatchHighlight();
}

void qcfProjectWindow::ShowMatchHighlight(const qcfStation* master, const qcfStation* slave)
{
    std::vector<TopoDS_Shape> shapes;
    std::vector<std::array<double, 3>> colors;
    if (master && !master->Shape().IsNull())
    {
        shapes.push_back(master->Shape());
        colors.push_back(qcfMatchVolumeDialog::MasterColor());
    }
    if (slave && slave != master && !slave->Shape().IsNull())
    {
        shapes.push_back(slave->Shape());
        colors.push_back(qcfMatchVolumeDialog::SlaveColor());
    }
    m_viewer->ViewManager()->SetHighlight(shapes, colors);
}

void qcfProjectWindow::ClearMatchHighlight()
{
    m_userActionController->RestoreHighlight();
}

bool qcfProjectWindow::ApplyMatchVolume(qcfStation* slave, const qcfStation* master)
{
    if (!m_project->MatchVolume(slave, master))
        return false;
    // Redraws parts, annotations and top views; charts, the property grid
    // and undo follow ProjectChanged.
    m_userActionController->UpdateGeometry(false);
    RefreshPropertyValues();
    emit selectionStateChanged();
    return true;
}

void qcfProjectWindow::SetStandardView(StandardView view)
{
    auto viewManager = m_viewer->ViewManager();
    switch (view)
    {
    case StandardView::Front:     viewManager->SetView(0, -1, 0, 0, 0, 1); break;
    case StandardView::Back:      viewManager->SetView(0, 1, 0, 0, 0, 1); break;
    case StandardView::Left:      viewManager->SetView(-1, 0, 0, 0, 0, 1); break;
    case StandardView::Right:     viewManager->SetView(1, 0, 0, 0, 0, 1); break;
    case StandardView::Top:       viewManager->SetView(0, 0, 1, 0, 1, 0); break;
    case StandardView::Bottom:    viewManager->SetView(0, 0, -1, 0, 1, 0); break;
    case StandardView::Isometric: viewManager->SetView(1, -1, 1, 0, 0, 1); break;
    }
}

void qcfProjectWindow::FrontView()
{
    m_viewer->ViewManager()->FrontView();
}

void qcfProjectWindow::onTreeContextMenuRequested(const QPoint& pos)
{
    QMenu menu;

    // On an item: that item's menu; the project node and the empty area
    // also expand / collapse the tree.
    const QModelIndex index = projectTree->indexAt(pos);
    if (index.isValid())
    {
        m_userActionController->ShowContextMenu(menu);
        const bool projectNode = !index.parent().isValid();
        if (!projectNode)
        {
            if (!menu.isEmpty())
                menu.exec(projectTree->viewport()->mapToGlobal(pos));
            return;
        }
        if (!menu.isEmpty())
            menu.addSeparator();
    }

    menu.addAction(style()->standardIcon(QStyle::SP_ArrowDown), "Expand All", projectTree, &QTreeView::expandAll);
    menu.addAction(style()->standardIcon(QStyle::SP_ArrowRight), "Collapse All", this, [this]()
    {
        projectTree->collapseAll();
        projectTree->expand(projectTree->model()->index(0, 0)); // keep the stations listed
    });

    menu.exec(projectTree->viewport()->mapToGlobal(pos));
}

void qcfProjectWindow::createDockWidgets()
{
    // =========================================================
    // Project Explorer
    // =========================================================

    auto* projectDock =
        new QDockWidget(
            "Project Explorer",
            this
        );

    projectDock->setObjectName(
        "ProjectExplorerDock"
    );

    projectDock->setAllowedAreas(
        Qt::LeftDockWidgetArea
    );

    projectTree =new qcfProjectTreeView(projectDock);
    projectTree->setContextMenuPolicy(
        Qt::CustomContextMenu
    );
    projectTree->setHeaderHidden(false);
    // Names are changed in the property grid only.
    projectTree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    connect(
        projectTree,
        &qcfProjectTreeView::customContextMenuRequested,
        this,
        &qcfProjectWindow::onTreeContextMenuRequested
    );

    projectDock->setWidget(projectTree);

    addDockWidget(
        Qt::LeftDockWidgetArea,
        projectDock
    );

    // =========================================================
    // Properties
    // =========================================================

    auto* propertiesDock =
        new QDockWidget(
            "Properties",
            this
        );

    propertiesDock->setObjectName(
        "PropertiesDock"
    );

    propertiesDock->setAllowedAreas(
        Qt::LeftDockWidgetArea
    );

    m_propertyBrowser = new QtTreePropertyBrowser(propertiesDock);
    m_propertyBrowser->setPropertiesWithoutValueMarked(true);
    m_propertyBrowser->setHeaderVisible(true);
    m_propertyBrowser->setResizeMode(QtTreePropertyBrowser::Interactive);
    m_propertyBrowser->setSplitterPosition(170);

    m_propertyManager = new QtVariantPropertyManager(this);
    m_propertyFactory = new QtVariantEditorFactory(this);
    m_propertyBrowser->setFactoryForManager(m_propertyManager, m_propertyFactory);

    connect(
        m_propertyManager,
        &QtVariantPropertyManager::valueChanged,
        this,
        &qcfProjectWindow::onPropertyValueChanged
    );

    propertiesDock->setWidget(
        m_propertyBrowser
    );

    addDockWidget(
        Qt::LeftDockWidgetArea,
        propertiesDock
    );

    // Left panels: 400 wide at the start, never narrower than 300.
    for (QDockWidget* dock : { projectDock, propertiesDock })
        dock->setMinimumWidth(300);
    QTimer::singleShot(0, this, [this, projectDock, propertiesDock]()
    {
        resizeDocks({ projectDock, propertiesDock }, { 400, 400 }, Qt::Horizontal);
    });

    // Closed panels come back from the ribbon (View > Panels).

    // =========================================================
    // Volume charts (shown and hidden from the ribbon)
    // =========================================================

    m_chartsDock = new QDockWidget("Volumes", this);
    m_chartsDock->setObjectName("VolumeChartsDock");
    m_chartsDock->setAllowedAreas(Qt::RightDockWidgetArea | Qt::LeftDockWidgetArea);
    m_chartsDock->setFeatures(QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable);
    m_charts = new qcfVolumeCharts(m_chartsDock);
    m_chartsDock->setWidget(m_charts);
    addDockWidget(Qt::RightDockWidgetArea, m_chartsDock);
    m_chartsDock->hide(); // shown from the ribbon
}
