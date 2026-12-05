#include "qcfProjectWindow.h"

#include <QDockWidget>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeView>



qcfProjectWindow::qcfProjectWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Project");

    m_viewer = new qcfViewer(this);

    setCentralWidget(m_viewer);

    createDockWidgets();
	m_userActionController = std::make_unique<UserActionController>();
    
}

qcfProjectWindow::~qcfProjectWindow()
{
    // QStandardItemModel deletes the items it holds, but the project item is
    // owned by a shared_ptr (project collection). Take it back out so it is
    // not deleted twice.
    if (projectTree && projectTree->selectionModel())
    {
        projectTree->selectionModel()->disconnect(this);
    }

    if (m_treeModel && m_treeModel->rowCount() > 0)
    {
        m_treeModel->takeRow(0);
    }
}

void qcfProjectWindow::onTreeSelectionChanged(
    const QItemSelection& selected,
    const QItemSelection& deselected)
{
    Q_UNUSED(selected);
    Q_UNUSED(deselected);

    m_userActionController->GetSelectedItems().clear();

    const QModelIndexList indexes = projectTree->selectionModel()->selectedIndexes();

    // QStandardItemModel kullandýðýnýzý varsayarsak:
    auto* model = qobject_cast<QStandardItemModel*>(projectTree->model());
    if (!model)
        return;

    for (const QModelIndex& index : indexes)
    {
        if (!index.isValid())
            continue;

        // TreeView'larda her satýr için birden fazla kolon seçildiyse 
        // mükerrer kayýt eklememek için sadece 0. kolonu baz alýn
        if (index.column() != 0)
            continue;

        // QModelIndex'ten doðru QStandardItem'ý çekin
        QStandardItem* rawItem = model->itemFromIndex(index);

        // Güvenli dönüþüm (dynamic_cast kullanýmý vtable hatasýný engeller)
        auto* item = dynamic_cast<qcfViewItem*>(rawItem);
        if (item)
        {
            m_userActionController->GetSelectedItems().push_back(item);
        }
    }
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

void qcfProjectWindow::SetProjectViewModel(
    std::shared_ptr<qcfProjectViewModel> viewModel)
{
    if (!viewModel)
        return;

    m_projectViewModel = viewModel;
    m_userActionController->SetProject(m_projectViewModel.get());
    m_userActionController->SetViewer(m_viewer);
    // Temporary test station
    m_projectViewModel->CreateStation();

    m_treeModel = new QStandardItemModel(this);

    m_treeModel->appendRow(m_projectViewModel.get());

    projectTree->setModel(m_treeModel);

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
}

void qcfProjectWindow::onTreeContextMenuRequested(const QPoint& pos)
{
    if (!projectTree->indexAt(pos).isValid())
        return;

    QMenu menu;

    m_userActionController->ShowContextMenu(menu);

    if (menu.isEmpty())
        return;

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

    propertiesTable =
        new QTableWidget(
            propertiesDock
        );

    propertiesTable->setColumnCount(2);

    propertiesTable->setHorizontalHeaderLabels(
        {
            "Property",
            "Value"
        }
    );

    propertiesTable
        ->horizontalHeader()
        ->setStretchLastSection(true);

    propertiesTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers
    );

    propertiesDock->setWidget(
        propertiesTable
    );

    addDockWidget(
        Qt::LeftDockWidgetArea,
        propertiesDock
    );

    // =========================================================
    // Output
    // =========================================================

    auto* outputDock =
        new QDockWidget(
            "Output",
            this
        );

    outputDock->setObjectName(
        "OutputDock"
    );

    outputDock->setAllowedAreas(
        Qt::BottomDockWidgetArea |
        Qt::TopDockWidgetArea
    );

    auto* output =
        new QTextEdit(outputDock);

    output->setReadOnly(true);

    outputDock->setWidget(output);

    addDockWidget(
        Qt::BottomDockWidgetArea,
        outputDock
    );
}
