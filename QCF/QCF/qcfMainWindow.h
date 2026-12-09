#pragma once

#include <QLabel>
#include <QMainWindow>
#include <QProgressBar>
#include <QTabWidget>
#include <memory>

#include <QAction>
#include <QIcon>
#include <QKeySequence>

namespace tt { class TabToolbar; }

class qcfProject;
class qcfProjectWindow;

class qcfMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit qcfMainWindow(QWidget* parent = nullptr);
    ~qcfMainWindow();

    // The slow part of start-up (the ribbon), run once the window is on
    // screen so the status bar can show the progress.
    void Initialize();
    // Opens a project file (or shows its tab when it is open already).
    void OpenProjectFile(const QString& fileName);

private:
    // Ribbon (TabToolbar) in place of a menu bar and tool bar.
    void createRibbon();
    // An action with an optional window-wide shortcut.
    QAction* createAction(const QIcon& icon, const QString& text,
        const QString& toolTip, const QKeySequence& shortcut = QKeySequence());
    void createStatusBar();

    // Progress in the status bar for slow work (start-up, opening a
    // project): Begin shows it, Step names the next step, End hides it.
    QProgressBar* m_progress = nullptr;
    QLabel* m_progressLabel = nullptr;
    void beginProgress(int steps);
    void progressStep(const QString& text);
    void endProgress();
    void createCentralWidget();

    void newProject();
    void openProject();
    void closeCurrentProject();
    bool saveProject();
    bool saveProjectAs();

    qcfProjectWindow* currentProjectWindow() const;
    // Opens a tab for the project; fileName may be empty (not saved yet).
    void addProjectTab(std::shared_ptr<qcfProject> project, const QString& fileName);
    // Opens an example as a new, unsaved project.
    void openExample(const QString& path);
    bool saveProjectTo(qcfProjectWindow* window, const QString& fileName);
    bool saveProjectAs(qcfProjectWindow* window);
    // Asks to save unsaved changes; false if the user cancels.
    bool maybeSave(qcfProjectWindow* window);
    // Closes the tab after maybeSave; false if cancelled.
    bool closeProjectTab(int index);
    // Tab text: project name, with "*" when modified.
    void updateTabTitle(qcfProjectWindow* window);

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QTabWidget* projectTabs = nullptr;
    tt::TabToolbar* m_ribbon = nullptr;
    QAction* m_sectionViewAction = nullptr;
    QAction* m_volumeTextAction = nullptr;
    QAction* m_dimensionsAction = nullptr;
    QAction* m_chartsAction = nullptr;
    QAction* m_moveUpAction = nullptr;
    QAction* m_moveDownAction = nullptr;
    void updateMoveActions();
    QAction* m_undoAction = nullptr;
    QAction* m_redoAction = nullptr;
    void updateUndoActions();
    QAction* m_transferDirectAction = nullptr;
    QAction* m_transferRotateAction = nullptr;
    class QActionGroup* m_transferActions = nullptr;
    // Ribbon transfer buttons follow the selected station(s).
    void updateTransferActions();
};
