#include "UserActionController.h"
#include <algorithm> // std::set_intersection ve std::sort için şart
#include <iterator>
#include <QMenu>
#include <QAction>
#include "qcfIcons.h"
#include "qcfSectionFactory.h"
#include "qcfSectionViewModel.h"

#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>

UserActionController::UserActionController(QObject* parent)
    : QObject(parent)
{
    m_addStationAction = new QAction("Add Station", this);
    connect(m_addStationAction, &QAction::triggered, this, &UserActionController::onAddStation);

    m_duplicateStationAction = new QAction("Duplicate", this);
    connect(m_duplicateStationAction, &QAction::triggered, this, &UserActionController::onDuplicateStation);

    m_matchVolumeAction = new QAction("Match Volume...", this);
    m_matchVolumeAction->setToolTip("Give a station (slave) the volume of another (master)");
    connect(m_matchVolumeAction, &QAction::triggered, this, &UserActionController::MatchVolumeRequested);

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
        else if (command == qcfCommandType::Duplicate)
        {
            menu.addAction(m_duplicateStationAction);
        }
        else if (command == qcfCommandType::CopyToWorkPiece || command == qcfCommandType::CopyToPunch ||
                 command == qcfCommandType::CopyToDie)
        {
            const char* text = command == qcfCommandType::CopyToPunch ? "Copy to Punch"
                : command == qcfCommandType::CopyToDie ? "Copy to Die" : "Copy to Work piece";
            QAction* action = menu.addAction(text);
            action->setToolTip("Add a copy at the end of that stack of the same station");
            connect(action, &QAction::triggered, this, [this, command]()
            {
                const std::vector<qcfViewItem*> items = m_selectedItems;
                for (qcfViewItem* item : items)
                    if (item)
                        item->ExecuteCommand(command, nullptr);
                UpdateGeometry(false);
            });
        }
        else if (command == qcfCommandType::MatchVolume)
        {
            menu.addAction(m_matchVolumeAction);
        }
        else if (command == qcfCommandType::DeleteItem)
        {
            menu.addAction(m_deleteItemAction);
        }
        else if (command == qcfCommandType::AddSection)
        {
            // One entry per registered section type.
            for (const qcfSectionFactory::Type& type : qcfSectionFactory::Types())
            {
                QAction* action = menu.addAction(
                    qcfIcons::Section(type.key),
                    QString::fromStdString(type.name));
                const std::string key = type.key;
                connect(action, &QAction::triggered, this, [this, key]() { AddSectionToSelection(key); });
            }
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

void UserActionController::UpdateStation(qcfStation* station)
{
    if (!station || !m_viewer)
        return;
    station->Layout(station->Origin());
    m_viewer->ViewManager()->UpdateStation(station);
    UpdateHighlight();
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

    // One section selected: its box and drag handles.
    std::vector<qcfViewHandle> handles;
    double bounds[6];
    bool hasBox = false;
    auto* sectionItem = m_selectedItems.size() == 1 ? dynamic_cast<qcfSectionViewModel*>(m_selectedItems[0]) : nullptr;
    if (sectionItem && sectionItem->Section())
    {
        const std::shared_ptr<qcfSection>& section = sectionItem->Section();
        const gp_Dir direction = section->Geometry()->Direction();
        const qcfPoint3D& origin = section->Position();
        for (const qcfSectionHandle& handle : section->Handles())
        {
            qcfViewHandle view;
            view.position[0] = origin.X() + handle.r + direction.X() * handle.z;
            view.position[1] = origin.Y() + direction.Y() * handle.z;
            view.position[2] = origin.Z() + direction.Z() * handle.z;
            view.direction[0] = handle.axial ? direction.X() : 1.0;
            view.direction[1] = handle.axial ? direction.Y() : 0.0;
            view.direction[2] = handle.axial ? direction.Z() : 0.0;
            view.round = handle.angle;
            handles.push_back(view);
        }
        const TopoDS_Shape& shape = section->Geometry()->GetShape();
        if (!shape.IsNull())
        {
            Bnd_Box box;
            BRepBndLib::Add(shape, box);
            if (!box.IsVoid())
            {
                box.Get(bounds[0], bounds[2], bounds[4], bounds[1], bounds[3], bounds[5]);
                hasBox = true;
            }
        }
    }
    m_viewer->ViewManager()->SetHandles(handles, hasBox ? bounds : nullptr);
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

void UserActionController::AddSectionToSelection(const std::string& typeKey)
{
    const std::vector<qcfViewItem*> items = m_selectedItems;
    for (qcfViewItem* item : items)
    {
        if (item)
            item->AddSection(typeKey);
    }
    UpdateGeometry();
}

void UserActionController::onAddStation()
{
    ExecuteOnSelection(qcfCommandType::CreateStation);
}

void UserActionController::onDuplicateStation()
{
    ExecuteOnSelection(qcfCommandType::Duplicate);
}

void UserActionController::AddStation()
{
    if (!m_project)
        return;
    m_project->CreateStation();
    UpdateGeometry(false);
}

void UserActionController::onMatchVolume()
{
    const std::vector<qcfViewItem*> items = m_selectedItems;
    for (qcfViewItem* item : items)
    {
        if (item)
            item->ExecuteCommand(qcfCommandType::MatchVolume, nullptr);
    }
    UpdateGeometry(false);
}
