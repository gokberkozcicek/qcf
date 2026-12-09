#include "qcfTransitionWindow.h"
#include "qcfQuickTourDialog.h"
#include "qcfStepExporter.h"
#include <QCloseEvent>
#include "qcfAboutDialog.h"
#include <QApplication>
#include <QActionGroup>
#include <QDir>
#include <QFileInfo>
#include <QCoreApplication>
#include <QCursor>
#include <QMenu>
#include "qcfMainWindow.h"
#include "qcfProjectWindow.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QApplication>
#include <QKeySequence>
#include <QScrollArea>
#include <QStatusBar>
#include <QTabWidget>
#include <QMessageBox>
#include <QStyle>
#include <QOpenGLWidget>

#include "qcfProject.h"
#include "qcfProjectSerializer.h"
#include "qcfIcons.h"

#include <TabToolbar/Group.h>
#include <TabToolbar/Page.h>
#include <TabToolbar/StyleTools.h>
#include <TabToolbar/SubGroup.h>
#include <TabToolbar/Styles.h>
#include <TabToolbar/TabToolbar.h>
qcfMainWindow::qcfMainWindow(QWidget* parent)
    : QMainWindow(parent)
{
    resize(1400, 900);

    setWindowTitle("QCF - Quick Cold Forging");

    // The ribbon follows in Initialize(), after the window is shown.
    createStatusBar();
    createCentralWidget();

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

    // The close button asks about unsaved changes (closeProjectTab).
    projectTabs->setTabsClosable(true);
    projectTabs->setMovable(true);
    projectTabs->setDocumentMode(true);

    connect(
        projectTabs,
        &QTabWidget::tabCloseRequested,
        this,
        [this](int index)
        {
            closeProjectTab(index);
        }
    );

    connect(
        projectTabs,
        &QTabWidget::currentChanged,
        this,
        [this](int index)
        {
            updateTransferActions();
            updateUndoActions();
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

namespace
{
    // TabToolbar's built-in styles take QPalette::Light, which is mid grey
    // in dark mode: build the style from the window palette instead.
    const char* const RibbonStyle = "QcfPalette";

    void RegisterRibbonStyle()
    {
        if (tt::IsStyleRegistered(RibbonStyle))
            return;
        tt::RegisterStyle(RibbonStyle, []() {
            const QPalette palette = QApplication::palette();
            const QColor window = palette.color(QPalette::Window);
            const bool dark = window.lightnessF() < 0.5;
            const QColor text = palette.color(QPalette::WindowText);
            const QColor bar = dark ? window.darker(125) : window.darker(103);
            const QColor border = dark ? window.lighter(160) : window.darker(125);
            const QColor tabUnselected = dark ? window.darker(115) : window.darker(103);

            tt::StyleParams* style = tt::CreateStyle("Threshold").release();
            style->ToolbarBackgroundColor = bar;
            style->PaneColor = window;
            style->TabSelectedColor = window;
            style->TabUnselectedColor = tabUnselected;
            style->BorderColor = border;
            style->TabHoverBorderColorTop = border;
            style->TabHoverBorderColorSide = border;
            style->TabUnselectedHoverBorderColorTop = border;
            style->TabUnselectedHoverBorderColorSide = border;
            style->TabFontColor = text;
            QColor groupName = text;
            groupName.setAlphaF(0.65);
            style->GroupNameColor = groupName;
            style->HideArrowColor = groupName;
            style->SeparatorColor = tt::Colors{ { 0.0f, Qt::transparent }, { 0.05f, Qt::transparent },
                                                { 0.051f, border }, { 0.95f, border },
                                                { 0.951f, Qt::transparent }, { 1.0f, Qt::transparent } };
            const QColor hover = dark ? window.lighter(145) : window.darker(108);
            const QColor pressed = dark ? window.lighter(185) : window.darker(120);
            style->AdditionalStyleSheet = QString(
                "QScrollArea, QScrollArea > QWidget { background-color: %6; border: 0px; }"
                "QToolButton { color: %1; }"
                "QToolButton:hover { background-color: %2; border: 1px solid %3; }"
                "QToolButton:pressed, QToolButton:checked { background-color: %4; border: 1px solid %3; }"
                "QToolButton:disabled { color: %5; }")
                .arg(text.name(), hover.name(), border.name(), pressed.name(),
                     palette.color(QPalette::Disabled, QPalette::WindowText).name(),
                     window.name());
            return style;
        });
    }

    // Already polished pages keep their old background: paint them directly.
    void PaintRibbonPages(tt::TabToolbar* ribbon)
    {
        const QColor pane = QApplication::palette().color(QPalette::Window);
        for (QScrollArea* area : ribbon->findChildren<QScrollArea*>())
        {
            for (QWidget* widget : { static_cast<QWidget*>(area), area->viewport(), area->widget() })
            {
                if (!widget)
                    continue;
                QPalette palette = widget->palette();
                palette.setColor(QPalette::Window, pane);
                palette.setColor(QPalette::Base, pane);
                widget->setPalette(palette);
                widget->setAutoFillBackground(true);
            }
            if (area->widget())
                area->widget()->setStyleSheet(QString("QWidget[TTPage=\"true\"] { background-color: %1; }").arg(pane.name()));
        }
    }
}

QAction* qcfMainWindow::createAction(const QIcon& icon, const QString& text,
    const QString& toolTip, const QKeySequence& shortcut)
{
    auto* action = new QAction(icon, text, this);
    action->setToolTip(toolTip);
    if (!shortcut.isEmpty())
    {
        action->setShortcut(shortcut);
        action->setShortcutContext(Qt::WindowShortcut);
        // Shortcuts must work while another ribbon page is shown.
        addAction(action);
    }
    return action;
}

void qcfMainWindow::createRibbon()
{
    RegisterRibbonStyle();
    m_ribbon = new tt::TabToolbar(this, 75, 3);
    m_ribbon->SetStyle(RibbonStyle);
    addToolBar(Qt::TopToolBarArea, m_ribbon);

    QStyle* st = style();
    tt::Page* home = m_ribbon->AddPage("Home");

    // File ----------------------------------------------------------------
    tt::Group* fileGroup = home->AddGroup("File");

    QAction* newAction = createAction(st->standardIcon(QStyle::SP_FileIcon),
        "New", "Create a new project (Ctrl+N)", QKeySequence::New);
    connect(newAction, &QAction::triggered, this, &qcfMainWindow::newProject);
    fileGroup->AddAction(QToolButton::DelayedPopup, newAction);

    QAction* openAction = createAction(st->standardIcon(QStyle::SP_DirOpenIcon),
        "Open", "Open a project (Ctrl+O)", QKeySequence::Open);
    connect(openAction, &QAction::triggered, this, &qcfMainWindow::openProject);
    fileGroup->AddAction(QToolButton::DelayedPopup, openAction);

    QAction* saveAction = createAction(st->standardIcon(QStyle::SP_DialogSaveButton),
        "Save", "Save the current project (Ctrl+S)", QKeySequence::Save);
    connect(saveAction, &QAction::triggered, this, &qcfMainWindow::saveProject);
    fileGroup->AddAction(QToolButton::DelayedPopup, saveAction);

    QAction* saveAsAction = createAction(st->standardIcon(QStyle::SP_DriveFDIcon),
        "Save As", "Save the current project under a new name (Ctrl+Shift+S)", QKeySequence::SaveAs);
    connect(saveAsAction, &QAction::triggered, this, [this]() { saveProjectAs(); });
    fileGroup->AddAction(QToolButton::DelayedPopup, saveAsAction);

    QAction* exportStepAction = createAction(qcfIcons::ExportStep(),
        "Export STEP", "Export the forging sequence as a STEP assembly (stations with work piece, punch and die)");
    connect(exportStepAction, &QAction::triggered, this, [this]()
    {
        qcfProjectWindow* window = currentProjectWindow();
        if (!window || !window->Project())
        {
            statusBar()->showMessage("Open a project first", 3000);
            return;
        }
        QString suggested = window->projectFile().isEmpty()
            ? QString::fromStdString(window->Project()->Name())
            : QFileInfo(window->projectFile()).absolutePath() + "/" + QFileInfo(window->projectFile()).completeBaseName();
        QString fileName = QFileDialog::getSaveFileName(this, "Export STEP", suggested + ".step",
            "STEP file (*.step *.stp)");
        if (fileName.isEmpty())
            return;
        const QString suffix = QFileInfo(fileName).suffix().toLower();
        if (suffix != "step" && suffix != "stp")
            fileName += ".step";
        QApplication::setOverrideCursor(Qt::WaitCursor);
        QString error;
        const bool ok = qcfStepExporter::Export(*window->Project(), fileName, &error);
        QApplication::restoreOverrideCursor();
        if (!ok)
        {
            QMessageBox::warning(this, "Export STEP", QString("Could not export %1:\n%2").arg(fileName, error));
            return;
        }
        statusBar()->showMessage(QString("Exported: %1").arg(fileName), 4000);
    });
    fileGroup->AddAction(QToolButton::DelayedPopup, exportStepAction);

    QAction* closeAction = createAction(st->standardIcon(QStyle::SP_DialogCloseButton),
        "Close", "Close the current project (Ctrl+W)", QKeySequence(Qt::CTRL | Qt::Key_W));
    connect(closeAction, &QAction::triggered, this, &qcfMainWindow::closeCurrentProject);
    // Not on the ribbon; Ctrl+W closes the current project.

    // Examples: every .qcf file in the examples folder next to the exe,
    // listed when the menu opens (files added later show up too).
    QMenu* examplesMenu = new QMenu(this);
    QAction* examplesAction = createAction(qcfIcons::Examples(),
        "Examples", "Open an example project");
    connect(examplesMenu, &QMenu::aboutToShow, this, [this, examplesMenu]()
    {
        examplesMenu->clear();
        const QDir folder(QCoreApplication::applicationDirPath() + "/examples");
        const QFileInfoList files = folder.entryInfoList({ "*.qcf" }, QDir::Files, QDir::Name);
        for (const QFileInfo& file : files)
        {
            const QString path = file.absoluteFilePath();
            examplesMenu->addAction(qcfIcons::Examples(), file.completeBaseName(), this, [this, path]()
            {
                openExample(path);
            });
        }
        if (files.isEmpty())
            examplesMenu->addAction(QString("No examples in %1").arg(QDir::toNativeSeparators(folder.path())))->setEnabled(false);
    });
    connect(examplesAction, &QAction::triggered, this, [examplesMenu]()
    {
        examplesMenu->popup(QCursor::pos());
    });
    fileGroup->AddAction(QToolButton::InstantPopup, examplesAction, examplesMenu);

    // Edit -------------------------------------------------------------------
    tt::Group* editGroup = home->AddGroup("Edit");
    m_undoAction = createAction(st->standardIcon(QStyle::SP_ArrowBack), "Undo",
        "Undo the last change (Ctrl+Z)", QKeySequence::Undo);
    m_redoAction = createAction(st->standardIcon(QStyle::SP_ArrowForward), "Redo",
        "Redo the change undone (Ctrl+Y)", QKeySequence::Redo);
    connect(m_undoAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->Undo();
    });
    connect(m_redoAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->Redo();
    });
    editGroup->AddAction(QToolButton::DelayedPopup, m_undoAction);
    editGroup->AddAction(QToolButton::DelayedPopup, m_redoAction);

    // Transfer ---------------------------------------------------------------
    // Direct / Rotate for the selected stations; one of them is checked.
    tt::Group* transferGroup = home->AddGroup("Transfer");
    m_transferDirectAction = createAction(qcfIcons::TransferDirect(), "Direct",
        "The part goes into the next station as it is");
    m_transferRotateAction = createAction(qcfIcons::TransferRotate(), "Rotate",
        "The part is turned over on the way to the next station");
    auto* transferActions = new QActionGroup(this);
    transferActions->setExclusive(true);
    for (QAction* action : { m_transferDirectAction, m_transferRotateAction })
    {
        action->setCheckable(true);
        transferActions->addAction(action);
    }
    connect(m_transferDirectAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->SetSelectedTransfer(qcfTransferType::Direct);
    });
    connect(m_transferRotateAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->SetSelectedTransfer(qcfTransferType::Rotate);
    });
    m_transferActions = transferActions;
    transferGroup->AddAction(QToolButton::DelayedPopup, m_transferDirectAction);
    transferGroup->AddAction(QToolButton::DelayedPopup, m_transferRotateAction);

    // Default station names ("Station n") numbered in order again.
    QAction* renumberAction = createAction(qcfIcons::RenumberStations(), "Renumber Stations",
        "Number the default station names (Station n) in order again, from 0; "
        "names you typed stay");
    connect(renumberAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->RenumberStations();
    });
    transferGroup->AddAction(QToolButton::DelayedPopup, renumberAction);
    updateTransferActions();
    updateUndoActions();

    // Stations -------------------------------------------------------------
    tt::Group* stationGroup = home->AddGroup("Stations");

    QAction* addStationAction = createAction(QIcon(":/QCF/icons/flag.png"),
        "Add Station", "Add a station: one cylinder with the previous station's diameter and volume");
    connect(addStationAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->AddStation();
    });
    stationGroup->AddAction(QToolButton::DelayedPopup, addStationAction);

    QAction* matchVolumeAction = createAction(qcfIcons::MatchVolume(),
        "Match Volume", "Give a station (slave) the volume of another (master): "
        "changes the height of the slave's top work piece section");
    connect(matchVolumeAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->MatchVolume();
    });
    stationGroup->AddAction(QToolButton::DelayedPopup, matchVolumeAction);

    // Move the selected station (or section) up / down in its list.
    m_moveUpAction = createAction(st->standardIcon(QStyle::SP_ArrowUp), "Move Up",
        "Move the selected station or section up in its list (Alt+Up)", QKeySequence(Qt::ALT | Qt::Key_Up));
    m_moveDownAction = createAction(st->standardIcon(QStyle::SP_ArrowDown), "Move Down",
        "Move the selected station or section down in its list (Alt+Down)", QKeySequence(Qt::ALT | Qt::Key_Down));
    connect(m_moveUpAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->MoveSelected(-1);
    });
    connect(m_moveDownAction, &QAction::triggered, this, [this]()
    {
        if (qcfProjectWindow* window = currentProjectWindow())
            window->MoveSelected(1);
    });
    stationGroup->AddAction(QToolButton::DelayedPopup, m_moveUpAction);
    stationGroup->AddAction(QToolButton::DelayedPopup, m_moveDownAction);
    updateMoveActions();

    // View -----------------------------------------------------------------
    tt::Group* viewGroup = home->AddGroup("View");

    // Standard viewports, three rows of small buttons.
    using View = qcfProjectWindow::StandardView;
    auto viewAction = [this](const QString& side, const QString& text, View view)
    {
        QAction* action = createAction(qcfIcons::StandardView(side), text,
            QString("%1 view, fit all").arg(text));
        connect(action, &QAction::triggered, this, [this, view]()
        {
            if (qcfProjectWindow* window = currentProjectWindow())
                window->SetStandardView(view);
        });
        return action;
    };
    tt::SubGroup* viewports = viewGroup->AddSubGroup(tt::SubGroup::Align::Yes);
    viewports->AddHorizontalButtons({
        { QToolButton::InstantPopup, viewAction("front", "Front", View::Front), nullptr },
        { QToolButton::InstantPopup, viewAction("back", "Back", View::Back), nullptr },
        { QToolButton::InstantPopup, viewAction("iso", "Isometric", View::Isometric), nullptr } });
    viewports->AddHorizontalButtons({
        { QToolButton::InstantPopup, viewAction("left", "Left", View::Left), nullptr },
        { QToolButton::InstantPopup, viewAction("right", "Right", View::Right), nullptr } });
    viewports->AddHorizontalButtons({
        { QToolButton::InstantPopup, viewAction("top", "Top", View::Top), nullptr },
        { QToolButton::InstantPopup, viewAction("bottom", "Bottom", View::Bottom), nullptr } });
    viewGroup->AddSeparator();

    m_sectionViewAction = createAction(qcfIcons::SectionView(),
        "Section View", "Show the parts cut in half (front view)");
    m_sectionViewAction->setCheckable(true);
    connect(m_sectionViewAction, &QAction::toggled, this, [this](bool on)
    {
        for (int i = 0; i < projectTabs->count(); ++i)
        {
            if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                window->SetSectionView(on);
        }
    });
    viewGroup->AddAction(QToolButton::DelayedPopup, m_sectionViewAction);

    m_volumeTextAction = createAction(qcfIcons::VolumeText(),
        "Volume Text", "Show each station's volume under its number");
    m_volumeTextAction->setCheckable(true);
    connect(m_volumeTextAction, &QAction::toggled, this, [this](bool on)
    {
        for (int i = 0; i < projectTabs->count(); ++i)
        {
            if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                window->SetShowVolumes(on);
        }
    });
    viewGroup->AddAction(QToolButton::DelayedPopup, m_volumeTextAction);

    m_dimensionsAction = createAction(qcfIcons::Dimensions(),
        "Dimensions", "Show the Ø and SW dimensions on the section view top views");
    m_dimensionsAction->setCheckable(true);
    m_dimensionsAction->setChecked(true);
    connect(m_dimensionsAction, &QAction::toggled, this, [this](bool on)
    {
        for (int i = 0; i < projectTabs->count(); ++i)
        {
            if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                window->SetShowDimensions(on);
        }
    });
    viewGroup->AddAction(QToolButton::DelayedPopup, m_dimensionsAction);

    // Panels: show a closed panel (Project Explorer, Properties, Output)
    // of the current project again.
    QMenu* panelsMenu = new QMenu(this);
    QAction* panelsAction = createAction(st->standardIcon(QStyle::SP_TitleBarNormalButton),
        "Panels", "Show or hide the panels of the current project");
    connect(panelsMenu, &QMenu::aboutToShow, this, [this, panelsMenu]()
    {
        panelsMenu->clear();
        qcfProjectWindow* window = currentProjectWindow();
        if (!window)
        {
            panelsMenu->addAction("No project open")->setEnabled(false);
            return;
        }
        for (QAction* action : window->PanelActions())
            panelsMenu->addAction(action);
    });
    viewGroup->AddAction(QToolButton::InstantPopup, panelsAction, panelsMenu);

    m_chartsAction = createAction(qcfIcons::Charts(),
        "Volume Charts", "Show or hide the station volume charts");
    m_chartsAction->setCheckable(true);
    m_chartsAction->setChecked(false);
    connect(m_chartsAction, &QAction::toggled, this, [this](bool on)
    {
        for (int i = 0; i < projectTabs->count(); ++i)
        {
            if (auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i)))
                window->SetChartsVisible(on);
        }
    });
    // Analysis -------------------------------------------------------------
    tt::Group* analysisGroup = home->AddGroup("Analysis");
    analysisGroup->AddAction(QToolButton::DelayedPopup, m_chartsAction);

    QAction* transitionAction = createAction(qcfIcons::TransferRotate(), "Transition Simulation",
        "Animate the part travelling from one station to another (direct or turned over)");
    connect(transitionAction, &QAction::triggered, this, [this]()
    {
        qcfProjectWindow* window = currentProjectWindow();
        if (!window || !window->Project())
        {
            statusBar()->showMessage("Open a project first", 3000);
            return;
        }
        auto* simulation = new qcfTransitionWindow(window->Project(), this);
        simulation->show();
    });
    analysisGroup->AddAction(QToolButton::DelayedPopup, transitionAction);

    // Help -----------------------------------------------------------------
    tt::Group* helpGroup = home->AddGroup("Help");
    QAction* aboutAction = createAction(QApplication::windowIcon(), "About",
        "About QCF: summary, developer, GitHub page and sponsoring");
    connect(aboutAction, &QAction::triggered, this, [this]()
    {
        qcfAboutDialog dialog(this);
        dialog.exec();
    });
    helpGroup->AddAction(QToolButton::DelayedPopup, aboutAction);

    QAction* tourAction = createAction(st->standardIcon(QStyle::SP_DialogHelpButton), "Quick Tour",
        "How to use the project tree, the 3D view and the keyboard");
    connect(tourAction, &QAction::triggered, this, [this]()
    {
        qcfQuickTourDialog dialog(this);
        dialog.exec();
    });
    helpGroup->AddAction(QToolButton::DelayedPopup, tourAction);

    // Keyboard only: switch project tabs.
    QAction* nextProjectAction = createAction(QIcon(), "Next Project", QString(),
        QKeySequence(Qt::CTRL | Qt::Key_Tab));
    connect(nextProjectAction, &QAction::triggered, this, [this]()
    {
        if (projectTabs->count() > 0)
            projectTabs->setCurrentIndex((projectTabs->currentIndex() + 1) % projectTabs->count());
    });
    QAction* previousProjectAction = createAction(QIcon(), "Previous Project", QString(),
        QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Tab));
    connect(previousProjectAction, &QAction::triggered, this, [this]()
    {
        if (projectTabs->count() > 0)
            projectTabs->setCurrentIndex((projectTabs->currentIndex() + projectTabs->count() - 1) % projectTabs->count());
    });

    PaintRibbonPages(m_ribbon);
    connect(m_ribbon, &tt::TabToolbar::StyleChanged, this, [this]() { PaintRibbonPages(m_ribbon); });
}


void qcfMainWindow::createStatusBar()
{
    m_progressLabel = new QLabel(this);
    m_progress = new QProgressBar(this);
    m_progress->setFixedWidth(220);
    m_progress->setMaximumHeight(16);
    m_progress->setTextVisible(false);
    statusBar()->addPermanentWidget(m_progressLabel);
    statusBar()->addPermanentWidget(m_progress);
    m_progressLabel->hide();
    m_progress->hide();
    statusBar()->showMessage("Starting...");
}

void qcfMainWindow::Initialize()
{
    beginProgress(2);
    progressStep("Building the ribbon...");
    createRibbon();
    progressStep("Ready");
    endProgress();
    statusBar()->showMessage("Ready", 3000);
}

void qcfMainWindow::beginProgress(int steps)
{
    m_progress->setRange(0, std::max(1, steps));
    m_progress->setValue(0);
    m_progressLabel->clear();
    m_progressLabel->show();
    m_progress->show();
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

void qcfMainWindow::progressStep(const QString& text)
{
    if (m_progress->value() < m_progress->maximum())
        m_progress->setValue(m_progress->value() + 1);
    m_progressLabel->setText(text);
    // Paint it before the next (blocking) step starts.
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
}

void qcfMainWindow::endProgress()
{
    m_progress->setValue(m_progress->maximum());
    m_progress->hide();
    m_progressLabel->hide();
}

void qcfMainWindow::newProject()
{
    beginProgress(1);
    progressStep("Creating the project...");
    auto project = std::make_shared<qcfProject>();
    project->AddStation();
    addProjectTab(project, QString());
    endProgress();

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
    OpenProjectFile(fileName);
}

void qcfMainWindow::OpenProjectFile(const QString& fileName)
{
    // Already open: show that tab.
    for (int i = 0; i < projectTabs->count(); ++i)
    {
        auto* open = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i));
        if (open && !open->projectFile().isEmpty() &&
            QFileInfo(open->projectFile()) == QFileInfo(fileName))
        {
            projectTabs->setCurrentIndex(i);
            return;
        }
    }

    QString error;
    QString warning;
    beginProgress(2);
    progressStep("Reading " + QFileInfo(fileName).fileName() + "...");
    std::shared_ptr<qcfProject> project = qcfProjectSerializer::Load(fileName, &error, &warning);
    if (!project)
    {
        endProgress();
        QMessageBox::warning(this, "Open QCF Project",
            QString("Could not open %1:\n%2").arg(fileName, error));
        return;
    }
    progressStep("Building the parts...");
    addProjectTab(project, fileName);
    endProgress();
    if (!warning.isEmpty())
        QMessageBox::information(this, "Open QCF Project", warning);

    statusBar()->showMessage(
        QString("Opened: %1")
        .arg(fileName),
        3000
    );
}

qcfProjectWindow* qcfMainWindow::currentProjectWindow() const
{
    // The ribbon is built before the tab widget exists.
    if (!projectTabs)
        return nullptr;
    return qobject_cast<qcfProjectWindow*>(projectTabs->currentWidget());
}

void qcfMainWindow::updateUndoActions()
{
    if (!m_undoAction || !m_redoAction)
        return;
    qcfProjectWindow* window = currentProjectWindow();
    m_undoAction->setEnabled(window && window->CanUndo());
    m_redoAction->setEnabled(window && window->CanRedo());
}

void qcfMainWindow::updateMoveActions()
{
    if (!m_moveUpAction || !m_moveDownAction)
        return;
    qcfProjectWindow* window = currentProjectWindow();
    m_moveUpAction->setEnabled(window && window->CanMoveSelected(-1));
    m_moveDownAction->setEnabled(window && window->CanMoveSelected(1));
}

void qcfMainWindow::updateTransferActions()
{
    updateMoveActions();
    if (!m_transferDirectAction || !m_transferRotateAction)
        return;
    qcfTransferType transfer = qcfTransferType::Direct;
    bool mixed = false;
    qcfProjectWindow* window = currentProjectWindow();
    const bool station = window && window->SelectedTransfer(transfer, mixed);

    m_transferDirectAction->setEnabled(station);
    m_transferRotateAction->setEnabled(station);
    // Nothing checked without a station, or when the stations differ.
    m_transferActions->setExclusive(false);
    m_transferDirectAction->setChecked(station && !mixed && transfer == qcfTransferType::Direct);
    m_transferRotateAction->setChecked(station && !mixed && transfer == qcfTransferType::Rotate);
    m_transferActions->setExclusive(true);
}

void qcfMainWindow::openExample(const QString& path)
{
    QString error;
    beginProgress(2);
    progressStep("Reading " + QFileInfo(path).completeBaseName() + "...");
    std::shared_ptr<qcfProject> project = qcfProjectSerializer::Load(path, &error);
    if (!project)
    {
        endProgress();
        QMessageBox::warning(this, "Open Example",
            QString("Could not open %1:\n%2").arg(path, error));
        return;
    }
    // No file name: Save asks where to save, the example stays as it is.
    progressStep("Building the parts...");
    addProjectTab(project, QString());
    endProgress();
    statusBar()->showMessage(QString("Opened example: %1").arg(QFileInfo(path).completeBaseName()), 3000);
}

void qcfMainWindow::addProjectTab(std::shared_ptr<qcfProject> project, const QString& fileName)
{
    auto* window = new qcfProjectWindow(projectTabs);
    window->SetProject(project);
    // The ribbon's transfer buttons follow this window's selection.
    connect(window, &qcfProjectWindow::selectionStateChanged, this, [this, window]()
    {
        if (window == currentProjectWindow())
            updateTransferActions();
    });
    if (m_sectionViewAction && m_sectionViewAction->isChecked())
        window->SetSectionView(true);
    if (m_volumeTextAction && m_volumeTextAction->isChecked())
        window->SetShowVolumes(true);
    if (m_dimensionsAction && !m_dimensionsAction->isChecked())
        window->SetShowDimensions(false);
    if (m_chartsAction)
        window->SetChartsVisible(m_chartsAction->isChecked());
    window->setProjectFile(fileName);

    const QString title = fileName.isEmpty()
        ? QString::fromStdString(project->Name())
        : QFileInfo(fileName).fileName();
    window->setProjectName(title);

    const int index = projectTabs->addTab(window, title);
    projectTabs->setCurrentIndex(index);

    // As created or opened: nothing to save yet.
    window->MarkSaved();
    connect(window, &qcfProjectWindow::modifiedChanged, this, [this, window]() { updateTabTitle(window); });
    connect(window, &qcfProjectWindow::undoStateChanged, this, [this, window]()
    {
        if (window == currentProjectWindow())
            updateUndoActions();
    });
    updateUndoActions();
    updateTabTitle(window);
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
    window->setProjectName(QFileInfo(fileName).fileName());
    window->MarkSaved();
    updateTabTitle(window);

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
    return saveProjectAs(currentProjectWindow());
}

bool qcfMainWindow::saveProjectAs(qcfProjectWindow* window)
{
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

    // Always the .qcf extension.
    QString target = fileName;
    if (QFileInfo(target).suffix().compare("qcf", Qt::CaseInsensitive) != 0)
        target += ".qcf";
    return saveProjectTo(window, target);
}

void qcfMainWindow::closeCurrentProject()
{
    closeProjectTab(projectTabs->currentIndex());
}

bool qcfMainWindow::closeProjectTab(int index)
{
    if (index < 0)
        return true;
    QWidget* widget = projectTabs->widget(index);
    auto* window = qobject_cast<qcfProjectWindow*>(widget);
    if (window)
    {
        projectTabs->setCurrentIndex(index);
        if (!maybeSave(window))
            return false;
    }
    projectTabs->removeTab(projectTabs->indexOf(widget));
    if (widget)
        widget->deleteLater();
    if (projectTabs->count() == 0)
        statusBar()->showMessage("No project open");
    return true;
}

bool qcfMainWindow::maybeSave(qcfProjectWindow* window)
{
    if (!window || !window->IsModified())
        return true;
    const QMessageBox::StandardButton answer = QMessageBox::question(this, "Unsaved changes",
        QString("%1 has unsaved changes. Save them?").arg(window->projectName()),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (answer == QMessageBox::Cancel)
        return false;
    if (answer == QMessageBox::Discard)
        return true;
    return window->projectFile().isEmpty() ? saveProjectAs(window)
                                           : saveProjectTo(window, window->projectFile());
}

void qcfMainWindow::updateTabTitle(qcfProjectWindow* window)
{
    const int index = projectTabs->indexOf(window);
    if (index < 0)
        return;
    const QString title = window->projectName() + (window->IsModified() ? "*" : "");
    projectTabs->setTabText(index, title);
    projectTabs->setTabToolTip(index, window->projectFile().isEmpty()
        ? QString("Not saved yet") : QDir::toNativeSeparators(window->projectFile()));
}

void qcfMainWindow::closeEvent(QCloseEvent* event)
{
    for (int i = 0; i < projectTabs->count(); ++i)
    {
        auto* window = qobject_cast<qcfProjectWindow*>(projectTabs->widget(i));
        if (window && window->IsModified())
        {
            projectTabs->setCurrentIndex(i);
            if (!maybeSave(window))
            {
                event->ignore();
                return;
            }
        }
    }
    event->accept();
}
