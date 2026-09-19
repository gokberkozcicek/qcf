#include "UserActionController.h"
#include <algorithm> // std::set_intersection ve std::sort için þart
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

    // Ýlk geçerli nesneyi bul
    size_t firstValidIdx = 0;
    while (firstValidIdx < m_selectedItems.size() && m_selectedItems[firstValidIdx] == nullptr)
    {
        ++firstValidIdx;
    }

    if (firstValidIdx >= m_selectedItems.size())
        return {};

    // Ýlk elemanýn komutlarýný al ve sýrala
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
       
        }
        else if (command == qcfCommandType::AddRectangularSection)
        {
        
        }
        else if (command == qcfCommandType::AddHexagonSection)
        {
           
        }
    }
}

void UserActionController::UpdateGeometry()
{
    m_project->RecalculatePositions();
    m_viewer->ViewManager()->SetProjectView(m_project);
}

void UserActionController::onDeleteItem()
{
    for (qcfViewItem* item : m_selectedItems)
    {
        if (item)
        {
            item->ExecuteCommand(qcfCommandType::DeleteItem, nullptr);
        }
    }
    UpdateGeometry();
}

void UserActionController::onAddSection()
{
    for (qcfViewItem* item : m_selectedItems)
    {
        if (item)
        {
            item->ExecuteCommand(qcfCommandType::AddCircularSection, nullptr);
        }
    }
    UpdateGeometry();
}


void UserActionController::onAddStation()
{
    for (qcfViewItem* item : m_selectedItems)
    {
        if (item)
        {
            item->ExecuteCommand(qcfCommandType::CreateStation, nullptr);
        }
    }
    m_viewer->ViewManager()->SetProjectView(m_project);
    UpdateGeometry();
}