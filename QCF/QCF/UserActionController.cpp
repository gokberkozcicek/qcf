#include "UserActionController.h"
#include <algorithm> // std::set_intersection ve std::sort için şart
#include <iterator>
#include <QMenu>
#include <QAction>

UserActionController::UserActionController(QObject* parent)
    : QObject(parent)
{
    m_addStationAction = new QAction("Add Station", this);
    connect(m_addStationAction, &QAction::triggered, this, &UserActionController::onAddStation);

    m_deleteItemAction = new QAction("Delete", this);
    connect(m_deleteItemAction, &QAction::triggered, this, &UserActionController::onDeleteItem);

    m_addCircularSectionAction = new QAction("Circular Section", this);
    connect(m_addCircularSectionAction, &QAction::triggered, this, &UserActionController::onAddCircularSection);

    m_addTrapezoidalSectionAction = new QAction("Trapezoidal Section", this);
    connect(m_addTrapezoidalSectionAction, &QAction::triggered, this, &UserActionController::onAddTrapezoidalSection);

    m_addHexagonSectionAction = new QAction("Hexagon Section", this);
    connect(m_addHexagonSectionAction, &QAction::triggered, this, &UserActionController::onAddHexagonSection);
}

UserActionController::~UserActionController() = default;

std::vector<qcfViewItem*>& UserActionController::GetSelectedItems()
{
    return m_selectedItems;
}

std::vector<qcfCommandType> UserActionController::GetCommonCommands()
{
    if (m_selectedItems.empty())
        return {};

    // İlk geçerli nesneyi bul
    size_t firstValidIdx = 0;
    while (firstValidIdx < m_selectedItems.size() && m_selectedItems[firstValidIdx] == nullptr)
    {
        ++firstValidIdx;
    }

    if (firstValidIdx >= m_selectedItems.size())
        return {};

    // İlk elemanın komutlarını al ve sırala
    std::vector<qcfCommandType> commonCommands = m_selectedItems[firstValidIdx]->SupportedCommands();
    std::sort(commonCommands.begin(), commonCommands.end());

    for (size_t i = firstValidIdx + 1; i < m_selectedItems.size(); ++i)
    {
        qcfViewItem* item = m_selectedItems[i];
        if (!item)
            continue;

        auto commands = item->SupportedCommands();
        std::sort(commands.begin(), commands.end());

        std::vector<qcfCommandType> intersection;

        std::set_intersection(
            commonCommands.begin(), commonCommands.end(),
            commands.begin(), commands.end(),
            std::back_inserter(intersection)
        );

        commonCommands = std::move(intersection);

        if (commonCommands.empty())
            break;
    }

    return commonCommands;
}

void UserActionController::ShowContextMenu(QMenu& menu)
{
    const std::vector<qcfCommandType> commonCommands = GetCommonCommands();
    for (const auto& command : commonCommands)
    {
        if (command == qcfCommandType::CreateStation)
        {
            menu.addAction(m_addStationAction);
        }
        else if (command == qcfCommandType::DeleteItem)
        {
            menu.addAction(m_deleteItemAction);
        }
        else if (command == qcfCommandType::AddCircularSection)
        {
            menu.addAction(m_addCircularSectionAction);
        }
        else if (command == qcfCommandType::AddTrapezoidalSection)
        {
            menu.addAction(m_addTrapezoidalSectionAction);
        }
        else if (command == qcfCommandType::AddHexagonSection)
        {
            menu.addAction(m_addHexagonSectionAction);
        }
    }
}

void UserActionController::UpdateGeometry(bool resetCamera)
{
    if (!m_project || !m_viewer)
        return;

    m_project->Project()->Layout();
    m_viewer->ViewManager()->SetProjectView(m_project->Project().get(), resetCamera);
    // The selected shapes were rebuilt: draw their highlight again.
    UpdateHighlight();
    emit ProjectChanged();
}

void UserActionController::UpdateHighlight()
{
    if (!m_viewer)
        return;

    std::vector<TopoDS_Shape> shapes;
    for (qcfViewItem* item : m_selectedItems)
    {
        if (!item)
            continue;
        TopoDS_Shape shape = item->HighlightShape();
        if (!shape.IsNull())
            shapes.push_back(shape);
    }
    m_viewer->ViewManager()->SetHighlight(shapes);
}

void UserActionController::ExecuteOnSelection(qcfCommandType command)
{
    // Work on a copy: commands change the model, and the selection model
    // then calls back into the tree view, which rebuilds m_selectedItems.
    const std::vector<qcfViewItem*> items = m_selectedItems;

    for (qcfViewItem* item : items)
    {
        if (item)
        {
            item->ExecuteCommand(command, nullptr);
        }
    }
    UpdateGeometry();
}

void UserActionController::onDeleteItem()
{
    const std::vector<qcfViewItem*> selected = m_selectedItems;
    m_selectedItems.clear();

    // Skip items whose parent (or grand parent) is also selected: deleting
    // the parent already deletes them, and they would be dangling pointers.
    std::vector<qcfViewItem*> toDelete;
    for (qcfViewItem* item : selected)
    {
        if (!item)
            continue;

        bool ancestorSelected = false;
        for (QStandardItem* parent = item->parent(); parent; parent = parent->parent())
        {
            if (std::find(selected.begin(), selected.end(), parent) != selected.end())
            {
                ancestorSelected = true;
                break;
            }
        }

        if (!ancestorSelected)
            toDelete.push_back(item);
    }

    for (qcfViewItem* item : toDelete)
    {
        item->ExecuteCommand(qcfCommandType::DeleteItem, nullptr);
    }
    UpdateGeometry();
}

void UserActionController::onAddCircularSection()
{
    ExecuteOnSelection(qcfCommandType::AddCircularSection);
}

void UserActionController::onAddHexagonSection()
{
    ExecuteOnSelection(qcfCommandType::AddHexagonSection);
}

void UserActionController::onAddTrapezoidalSection()
{
    ExecuteOnSelection(qcfCommandType::AddTrapezoidalSection);
}

void UserActionController::onAddStation()
{
    ExecuteOnSelection(qcfCommandType::CreateStation);
}