#include "UserActionController.h"
#include <iterator>
#include <qmessagebox.h>

UserActionController::UserActionController(QObject* parent)
    : QObject(parent)
{
	m_addStationAction = new QAction("Add Station", this);
	connect(m_addStationAction, &QAction::triggered, this, &UserActionController::onAddStation);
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

    std::vector<qcfCommandType> commonCommands =
        m_selectedItems.front()->SupportedCommands();

    for (size_t i = 1; i < m_selectedItems.size(); ++i)
    {
        const auto commands = m_selectedItems[i]->SupportedCommands();

        std::vector<qcfCommandType> intersection;

        std::set_intersection(
            commonCommands.begin(),
            commonCommands.end(),
            commands.begin(),
            commands.end(),
            std::back_inserter(intersection));

        commonCommands = std::move(intersection);

        if (commonCommands.empty())
            break;
    }

    return commonCommands;
}

void UserActionController::ShowContextMenu(QMenu& menu)
{
    std::vector<qcfCommandType> commonCommands=GetCommonCommands();
    for(const auto& command:commonCommands)
    {
        if (command==qcfCommandType::AddStation)
        {
			menu.addAction(m_addStationAction);
        }
	}
}
void UserActionController::onAddStation() {
    for (qcfViewItem* item : m_selectedItems)
    {
        if (!item)
            continue;

        item->ExecuteCommand(qcfCommandType::AddStation,nullptr);
    }
}
