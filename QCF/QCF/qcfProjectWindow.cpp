#include "qcfProjectWindow.h"

#include <QDockWidget>
#include <QLabel>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QHeaderView>

#include "qcfProjectTreeModel.h"
qcfProjectWindow::qcfProjectWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Project");

    m_viewer = new qcfViewer(this);
	m_viewer->ViewManager()->CADRenderer()->AddDumyShape();
    setCentralWidget(m_viewer);

    createDockWidgets();

}

qcfProjectWindow::~qcfProjectWindow()
{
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

void qcfProjectWindow::SetProjectViewModel(std::shared_ptr<qcfProjectViewModel> viewModel)
{
	m_projectViewModel = viewModel;
	m_projectViewModel->AddStation(std::make_shared<qcfStationViewModel>());
	qcfProjectTreeModel* treeModel = new qcfProjectTreeModel(m_projectViewModel, this);
    projectTree->setModel(treeModel);
    projectTree->setHeaderHidden(true);
    projectTree->expandAll();
    
}

void qcfProjectWindow::createDockWidgets() {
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

    projectTree =new QTreeView(projectDock);

    projectTree->setHeaderHidden(false);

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

    propertiesTable->horizontalHeader()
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
