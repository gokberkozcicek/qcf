#include "qcfProjectWindow.h"

#include <QDockWidget>
#include <QLabel>
#include <QTableWidget>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QHeaderView>

qcfProjectWindow::qcfProjectWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle("Project");

    createCentralWidget();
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
}

void qcfProjectWindow::createCentralWidget()
{
    editor = new QTextEdit(this);

    editor->setPlaceholderText(
        "Project editor..."
    );

    setCentralWidget(editor);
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
        Qt::LeftDockWidgetArea |
        Qt::RightDockWidgetArea
    );

    projectTree =
        new QTreeWidget(projectDock);

    projectTree->setHeaderLabel(
        "Project"
    );

    // Example project tree
    auto* root =
        new QTreeWidgetItem(
            projectTree
        );

    root->setText(
        0,
        m_projectName.isEmpty()
        ? "Project"
        : m_projectName
    );

    auto* volume =
        new QTreeWidgetItem(root);

    volume->setText(
        0,
        "Volume Calculations"
    );

    auto* materials =
        new QTreeWidgetItem(root);

    materials->setText(
        0,
        "Materials"
    );

    auto* results =
        new QTreeWidgetItem(root);

    results->setText(
        0,
        "Results"
    );

    projectTree->expandAll();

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
        Qt::LeftDockWidgetArea |
        Qt::RightDockWidgetArea
    );

    propertiesTable =
        new QTableWidget(
            propertiesDock
        );

    propertiesTable->setColumnCount(2);
    propertiesTable->setRowCount(4);

    propertiesTable->setHorizontalHeaderLabels(
        {
            "Property",
            "Value"
        }
    );

    propertiesTable->setItem(
        0,
        0,
        new QTableWidgetItem("Name")
    );

    propertiesTable->setItem(
        0,
        1,
        new QTableWidgetItem(
            m_projectName
        )
    );

    propertiesTable->setItem(
        1,
        0,
        new QTableWidgetItem("Type")
    );

    propertiesTable->setItem(
        1,
        1,
        new QTableWidgetItem(
            "QCF Project"
        )
    );

    propertiesTable->setItem(
        2,
        0,
        new QTableWidgetItem("Status")
    );

    propertiesTable->setItem(
        2,
        1,
        new QTableWidgetItem(
            "Ready"
        )
    );

    propertiesTable->setItem(
        3,
        0,
        new QTableWidgetItem("Units")
    );

    propertiesTable->setItem(
        3,
        1,
        new QTableWidgetItem(
            "SI"
        )
    );

    propertiesTable->horizontalHeader()
        ->setStretchLastSection(true);

    propertiesDock->setWidget(
        propertiesTable
    );

    addDockWidget(
        Qt::RightDockWidgetArea,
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

    output->setPlainText(
        "QCF Output\n"
        "-----------\n"
        "Project loaded.\n"
    );

    outputDock->setWidget(output);

    addDockWidget(
        Qt::BottomDockWidgetArea,
        outputDock
    );
}
