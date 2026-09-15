#include "qcfProjectWindow.h"

#include <QDockWidget>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMessageBox>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeView>

#include "qcfProjectTreeModel.h"

qcfProjectWindow::qcfProjectWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Project");

    m_viewer = new qcfViewer(this);

    m_viewer
        ->ViewManager()
        ->CADRenderer()
        ->AddDumyShape();

    setCentralWidget(m_viewer);

    createDockWidgets();
	m_userActionController = std::make_unique<UserActionController>();
}

qcfProjectWindow::~qcfProjectWindow()
{
}

void qcfProjectWindow::onTreeSelectionChanged(
    const QItemSelection& selected,
    const QItemSelection& deselected)
{
    Q_UNUSED(selected);
    Q_UNUSED(deselected);

    // Listeyi her seçim deðiþiminde sýfýrlayýn
    m_userActionController->GetSelectedItems().clear();

    const QModelIndexList indexes = projectTree->selectionModel()->selectedIndexes();

    for (const QModelIndex& index : indexes)
    {
        if (!index.isValid())
            continue;

        auto* item = static_cast<qcfViewItem*>(index.internalPointer());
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

    // Temporary test station.
	m_projectViewModel->AddStation();

    auto* treeModel =
        new qcfProjectTreeModel(
            m_projectViewModel,
            this
        );

    // IMPORTANT:
    // setModel() must happen before accessing
    // projectTree->selectionModel().
    projectTree->setModel(treeModel);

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
    QMenu menu;

    m_userActionController->ShowContextMenu(menu);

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
