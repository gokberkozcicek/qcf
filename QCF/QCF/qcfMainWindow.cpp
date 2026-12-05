#include "qcfMainWindow.h"
#include "qcfProjectWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include <qstyle.h>
qcfMainWindow::qcfMainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    resize(1400, 900);

    setWindowTitle("Quick Cold Forging");

    createMenus();
    createToolBar();
    createCentralWidget();
    createStatusBar();
	m_projectCollectionViewModel = std::make_unique<qcfProjectCollectionViewModel>();
}

qcfMainWindow::~qcfMainWindow()
{
    // Project windows hand their project item back to the collection when
    // they are destroyed, so they must go before the collection does.
    // (Members are destroyed before Qt deletes child widgets.)
    // This also covers closed tabs whose deleteLater() has not run yet.
    const auto projectWindows = findChildren<qcfProjectWindow*>();
    qDeleteAll(projectWindows);
}

void qcfMainWindow::createCentralWidget()
{
    projectTabs = new QTabWidget(this);

    projectTabs->setTabsClosable(true);
    projectTabs->setMovable(true);
    projectTabs->setDocumentMode(true);

    connect(
        projectTabs,
        &QTabWidget::tabCloseRequested,
        this,
        [this](int index)
        {
            QWidget* widget = projectTabs->widget(index);

            if (!widget)
                return;

            projectTabs->removeTab(index);
            widget->deleteLater();

            if (projectTabs->count() == 0)
                statusBar()->showMessage("No project open");
        }
    );

    connect(
        projectTabs,
        &QTabWidget::currentChanged,
        this,
        [this](int index)
        {
            if (index < 0)
            {
                statusBar()->showMessage("No project open");
                return;
            }

            statusBar()->showMessage(
                QString("Project: %1")
                .arg(projectTabs->tabText(index))
            );
        }
    );

    setCentralWidget(projectTabs);
}

void qcfMainWindow::createMenus()
{
    // =========================================================
    // File
    // =========================================================

    QMenu* fileMenu = menuBar()->addMenu("&File");

    QAction* newAction =
        fileMenu->addAction("&New Project");

    newAction->setShortcut(QKeySequence::New);

    connect(
        newAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::newProject
    );

    QAction* openAction =
        fileMenu->addAction("&Open Project...");

    openAction->setShortcut(QKeySequence::Open);

    connect(
        openAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::openProject
    );

    fileMenu->addSeparator();

    QAction* closeAction =
        fileMenu->addAction("&Close Project");

    closeAction->setShortcut(
        QKeySequence(Qt::CTRL | Qt::Key_W)
    );

    connect(
        closeAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::closeCurrentProject
    );

    fileMenu->addSeparator();

    QAction* saveAction =
        fileMenu->addAction("&Save");

    saveAction->setShortcut(QKeySequence::Save);

    QAction* saveAsAction =
        fileMenu->addAction("Save &As...");

    Q_UNUSED(saveAction);
    Q_UNUSED(saveAsAction);

    fileMenu->addSeparator();

    QAction* exitAction =
        fileMenu->addAction("E&xit");

    exitAction->setShortcut(QKeySequence::Quit);

    connect(
        exitAction,
        &QAction::triggered,
        this,
        &QMainWindow::close
    );

    // =========================================================
    // Edit
    // =========================================================

    QMenu* editMenu = menuBar()->addMenu("&Edit");

    QAction* undoAction =
        editMenu->addAction("&Undo");

    undoAction->setShortcut(QKeySequence::Undo);

    QAction* redoAction =
        editMenu->addAction("&Redo");

    redoAction->setShortcut(QKeySequence::Redo);

    editMenu->addSeparator();

    QAction* cutAction =
        editMenu->addAction("Cu&t");

    cutAction->setShortcut(QKeySequence::Cut);

    QAction* copyAction =
        editMenu->addAction("&Copy");

    copyAction->setShortcut(QKeySequence::Copy);

    QAction* pasteAction =
        editMenu->addAction("&Paste");

    pasteAction->setShortcut(QKeySequence::Paste);

    // =========================================================
    // View
    // =========================================================

    QMenu* viewMenu = menuBar()->addMenu("&View");

    QAction* nextProjectAction =
        viewMenu->addAction("Next Project");

    nextProjectAction->setShortcut(
        QKeySequence(Qt::CTRL | Qt::Key_Tab)
    );

    connect(
        nextProjectAction,
        &QAction::triggered,
        this,
        [this]()
        {
            if (projectTabs->count() == 0)
                return;

            int next =
                (projectTabs->currentIndex() + 1)
                % projectTabs->count();

            projectTabs->setCurrentIndex(next);
        }
    );

    QAction* previousProjectAction =
        viewMenu->addAction("Previous Project");

    previousProjectAction->setShortcut(
        QKeySequence(
            Qt::CTRL |
            Qt::SHIFT |
            Qt::Key_Tab
        )
    );

    connect(
        previousProjectAction,
        &QAction::triggered,
        this,
        [this]()
        {
            if (projectTabs->count() == 0)
                return;

            int previous =
                projectTabs->currentIndex() - 1;

            if (previous < 0)
                previous = projectTabs->count() - 1;

            projectTabs->setCurrentIndex(previous);
        }
    );

    // =========================================================
    // Help
    // =========================================================

    QMenu* helpMenu = menuBar()->addMenu("&Help");

    QAction* aboutAction =
        helpMenu->addAction("&About QCF");

    connect(
        aboutAction,
        &QAction::triggered,
        this,
        [this]()
        {
            statusBar()->showMessage(
                "QCF - Project Application",
                3000
            );
        }
    );
}

void qcfMainWindow::createToolBar()
{
    QToolBar* toolBar =
        addToolBar("Main Toolbar");

    toolBar->setObjectName("MainToolBar");
    toolBar->setMovable(true);

    // =========================================================
    // New Project
    // =========================================================

    QAction* newAction =
        new QAction(
            style()->standardIcon(
                QStyle::SP_FileIcon
            ),
            "New",
            this
        );

    newAction->setToolTip(
        "Create a new project"
    );

    newAction->setShortcut(QKeySequence::New);

    connect(
        newAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::newProject
    );

    toolBar->addAction(newAction);


    // =========================================================
    // Open Project
    // =========================================================

    QAction* openAction =
        new QAction(
            style()->standardIcon(
                QStyle::SP_DirOpenIcon
            ),
            "Open",
            this
        );

    openAction->setToolTip(
        "Open a project"
    );

    openAction->setShortcut(QKeySequence::Open);

    connect(
        openAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::openProject
    );

    toolBar->addAction(openAction);


    // =========================================================
    // Save
    // =========================================================

    QAction* saveAction =
        new QAction(
            style()->standardIcon(
                QStyle::SP_DialogSaveButton
            ),
            "Save",
            this
        );

    saveAction->setToolTip(
        "Save current project"
    );

    saveAction->setShortcut(QKeySequence::Save);

    toolBar->addAction(saveAction);


    toolBar->addSeparator();


    // =========================================================
    // Close Project
    // =========================================================

    QAction* closeAction =
        new QAction(
            style()->standardIcon(
                QStyle::SP_DialogCloseButton
            ),
            "Close",
            this
        );

    closeAction->setToolTip(
        "Close current project"
    );

    closeAction->setShortcut(
        QKeySequence(Qt::CTRL | Qt::Key_W)
    );

    connect(
        closeAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::closeCurrentProject
    );

    toolBar->addAction(closeAction);
}


void qcfMainWindow::createStatusBar()
{
    statusBar()->showMessage("Ready");
}

void qcfMainWindow::newProject()
{
    
    auto* project =
        new qcfProjectWindow(this);

    project->setProjectName("Untitled Project");
	
    int index =
        projectTabs->addTab(
            project,
            "Untitled Project"
        );

    projectTabs->setCurrentIndex(index);

    statusBar()->showMessage(
        "New project created",
        3000
    );
    project->SetProjectViewModel(m_projectCollectionViewModel->CreateNewProject("Untitled Project"));
}

void qcfMainWindow::openProject()
{
    QString fileName =
        QFileDialog::getOpenFileName(
            this,
            "Open QCF Project",
            QString(),
            "QCF Project (*.qcf);;All Files (*)"
        );

    if (fileName.isEmpty())
        return;

    QFileInfo fileInfo(fileName);

    auto* project =
        new qcfProjectWindow(this);

    project->setProjectName(
        fileInfo.completeBaseName()
    );

    project->setProjectFile(fileName);

    int index =
        projectTabs->addTab(
            project,
            fileInfo.fileName()
        );

    projectTabs->setCurrentIndex(index);

    statusBar()->showMessage(
        QString("Opened: %1")
        .arg(fileName),
        3000
    );
}

void qcfMainWindow::closeCurrentProject()
{
    int index =
        projectTabs->currentIndex();

    if (index < 0)
        return;

    QWidget* widget =
        projectTabs->widget(index);

    projectTabs->removeTab(index);

    if (widget)
        widget->deleteLater();
}
