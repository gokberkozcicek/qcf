#pragma once

#include <QMainWindow>

class QTabWidget;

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

private:
    QTabWidget* projectTabs;
};
