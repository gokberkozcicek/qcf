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
#include <QMessageBox>
#include <QStyle>
#include <QOpenGLWidget>

#include "qcfProject.h"
#include "qcfProjectSerializer.h"
#include "qcfIcons.h"
qcfMainWindow::qcfMainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    resize(1400, 900);

    setWindowTitle("Quick Cold Forging");

    createMenus();
    createToolBar();
    createCentralWidget();
    createStatusBar();

    // The 3D views are OpenGL widgets. The first one added to a window that
    // was shown without one makes Qt destroy and re-create the whole
    // window (it flashes away when a project is opened). A hidden OpenGL
    // widget from the start lets the window be created that way once.
    auto* openGLPlaceholder = new QOpenGLWidget(this);
    openGLPlaceholder->setFixedSize(1, 1);
    openGLPlaceholder->hide();
}

qcfMainWindow::~qcfMainWindow()
{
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

    connect(saveAction, &QAction::triggered, this, &qcfMainWindow::saveProject);

    QAction* saveAsAction =
        fileMenu->addAction("Save &As...");

    saveAsAction->setShortcut(QKeySequence::SaveAs);

    connect(saveAsAction, &QAction::triggered, this, &qcfMainWindow::saveProjectAs);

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

    connect(saveAction, &QAction::triggered, this, &qcfMainWindow::saveProject);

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

    connect(
        closeAction,
        &QAction::triggered,
        this,
        &qcfMainWindow::closeCurrentProject
    );

    toolBar->addAction(closeAction);

    toolBar->addSeparator();

    // =========================================================
    // Add Station
    // =========================================================

    QAction* addStationAction =
        new QAction(
            QIcon(":/QCF/icons/flag.png"),
            "Add Station",
            this
        );

    addStationAction->setToolTip(
        "Add a station (a copy of the last one)"
    );

    connect(
        addStationAction,
        &QAction::triggered,
        this,
        [this]()
        {
            if (qcfProjectWindow* window = currentProjectWindow())
                window->AddStation();
        }
    );

    toolBar->addAction(addStationAction);

    toolBar->addSeparator();

    // =========================================================
    // Section view
    // =========================================================

    m_sectionViewAction =
        new QAction(
            qcfIcons::SectionView(),
            "Section View",
            this
        );

    m_sectionViewAction->setCheckable(true);
    m_sectionViewAction->setToolTip(
        "Show the parts cut in half (front view)"
    );

    connect(
        m_sectionViewAction,
        &QAction::toggled,
        this,
        [this](bool on)
        {
            for (int i = 0; i < projectTabs->count(); ++i)
            {
                if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                    window->SetSectionView(on);
            }
        }
    );

    toolBar->addAction(m_sectionViewAction);

    // =========================================================
    // Volume text
    // =========================================================

    m_volumeTextAction =
        new QAction(
            qcfIcons::VolumeText(),
            "Volume Text",
            this
        );

    m_volumeTextAction->setCheckable(true);
    m_volumeTextAction->setToolTip(
        "Show each station's volume under its number"
    );

    connect(
        m_volumeTextAction,
        &QAction::toggled,
        this,
        [this](bool on)
        {
            for (int i = 0; i < projectTabs->count(); ++i)
            {
                if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                    window->SetShowVolumes(on);
            }
        }
    );

    toolBar->addAction(m_volumeTextAction);
}


void qcfMainWindow::createStatusBar()
{
    statusBar()->showMessage("Ready");
}

void qcfMainWindow::newProject()
{
    auto project = std::make_shared<qcfProject>();
    project->AddStation();
    addProjectTab(project, QString());

    statusBar()->showMessage(
        "New project created",
        3000
    );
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

    QString error;
    std::shared_ptr<qcfProject> project = qcfProjectSerializer::Load(fileName, &error);
    if (!project)
    {
        QMessageBox::warning(this, "Open QCF Project",
            QString("Could not open %1:\n%2").arg(fileName, error));
        return;
    }

    addProjectTab(project, fileName);

    statusBar()->showMessage(
        QString("Opened: %1")
        .arg(fileName),
        3000
    );
}

qcfProjectWindow* qcfMainWindow::currentProjectWindow() const
{
    return qobject_cast<qcfProjectWindow*>(projectTabs->currentWidget());
}

void qcfMainWindow::addProjectTab(std::shared_ptr<qcfProject> project, const QString& fileName)
{
    auto* window = new qcfProjectWindow(projectTabs);
    window->SetProject(project);
    if (m_sectionViewAction && m_sectionViewAction->isChecked())
        window->SetSectionView(true);
    if (m_volumeTextAction && m_volumeTextAction->isChecked())
        window->SetShowVolumes(true);
    window->setProjectFile(fileName);

    const QString title = fileName.isEmpty()
        ? QString::fromStdString(project->Name())
        : QFileInfo(fileName).fileName();
    window->setProjectName(title);

    const int index = projectTabs->addTab(window, title);
    projectTabs->setCurrentIndex(index);
}

bool qcfMainWindow::saveProjectTo(qcfProjectWindow* window, const QString& fileName)
{
    QString error;
    if (!qcfProjectSerializer::Save(*window->Project(), fileName, &error))
    {
        QMessageBox::warning(this, "Save QCF Project",
            QString("Could not save %1:\n%2").arg(fileName, error));
        return false;
    }

    window->setProjectFile(fileName);
    const QString title = QFileInfo(fileName).fileName();
    window->setProjectName(title);
    const int index = projectTabs->indexOf(window);
    if (index >= 0)
        projectTabs->setTabText(index, title);

    statusBar()->showMessage(QString("Saved: %1").arg(fileName), 3000);
    return true;
}

bool qcfMainWindow::saveProject()
{
    qcfProjectWindow* window = currentProjectWindow();
    if (!window)
        return false;

    if (window->projectFile().isEmpty())
        return saveProjectAs();

    return saveProjectTo(window, window->projectFile());
}

bool qcfMainWindow::saveProjectAs()
{
    qcfProjectWindow* window = currentProjectWindow();
    if (!window)
        return false;

    const QString fileName =
        QFileDialog::getSaveFileName(
            this,
            "Save QCF Project",
            window->projectFile().isEmpty()
                ? QString::fromStdString(window->Project()->Name()) + ".qcf"
                : window->projectFile(),
            "QCF Project (*.qcf)"
        );

    if (fileName.isEmpty())
        return false;

    return saveProjectTo(window, fileName);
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
