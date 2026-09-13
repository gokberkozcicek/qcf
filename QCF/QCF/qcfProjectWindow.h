#pragma once

#include <QMainWindow>
#include "qcfProjectViewModel.h"
#include <qtreewidget.h>
#include <QTableWidget.h>
#include <QTextEdit.h>
#include <QLabel.h>


class qcfProjectWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit qcfProjectWindow(QWidget* parent = nullptr);
    ~qcfProjectWindow();

    void setProjectName(const QString& name);
    void setProjectFile(const QString& fileName);

    QString projectName() const;
    QString projectFile() const;
	void SetProjectViewModel(std::shared_ptr<qcfProjectViewModel> viewModel);
private:
    void createCentralWidget();
    void createDockWidgets();

private:
    QString m_projectName;
    QString m_projectFile;
    QTextEdit* editor;
    QTreeWidget* projectTree;
    QTableWidget* propertiesTable;
	std::shared_ptr<qcfProjectViewModel> m_projectViewModel;
};
