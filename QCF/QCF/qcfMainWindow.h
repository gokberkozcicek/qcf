#pragma once

#include <QMainWindow>
#include <QTabWidget>
#include <memory>

class qcfProject;
class qcfProjectWindow;

class qcfMainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit qcfMainWindow(QWidget* parent = nullptr);
    ~qcfMainWindow();

private:
    void createMenus();
    void createToolBar();
    void createStatusBar();
    void createCentralWidget();

    void newProject();
    void openProject();
    void closeCurrentProject();
    bool saveProject();
    bool saveProjectAs();

    qcfProjectWindow* currentProjectWindow() const;
    // Opens a tab for the project; fileName may be empty (not saved yet).
    void addProjectTab(std::shared_ptr<qcfProject> project, const QString& fileName);
    bool saveProjectTo(qcfProjectWindow* window, const QString& fileName);

private:
    QTabWidget* projectTabs = nullptr;
    QAction* m_sectionViewAction = nullptr;
    QAction* m_volumeTextAction = nullptr;
};
