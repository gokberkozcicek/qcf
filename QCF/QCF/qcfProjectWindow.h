#pragma once

#include <QMainWindow>
#include "qcfProjectViewModel.h"
#include <qcfProjectTreeView.h>
#include <QTableWidget>
#include <QTextEdit>
#include <QLabel>
#include "qcfViewer.h"
#include <QItemSelection>
#include <vector>
#include "UserActionController.h"
#include <QStandardItemModel>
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
private slots:
    void onTreeSelectionChanged(const QItemSelection& selected, const QItemSelection& deselected);
    void onTreeContextMenuRequested(const QPoint& pos);
private:
    void createDockWidgets();
    QString m_projectName;
    QString m_projectFile;
    qcfProjectTreeView* projectTree = nullptr;
    QTableWidget* propertiesTable = nullptr;
	std::shared_ptr<qcfProjectViewModel> m_projectViewModel;
    QStandardItemModel* m_treeModel = nullptr;
	qcfViewer* m_viewer = nullptr;
	std::unique_ptr<UserActionController> m_userActionController;
};
