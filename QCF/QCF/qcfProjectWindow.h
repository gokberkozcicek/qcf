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
#include <QPersistentModelIndex>
#include <map>
#include <string>

class QtTreePropertyBrowser;
class QtVariantPropertyManager;
class QtVariantEditorFactory;
class QtProperty;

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
    void onPropertyValueChanged(QtProperty* property, const QVariant& value);
private:
    void createDockWidgets();
    // Property grid: shows the single selected tree item, edits go back
    // through qcfViewItem::SetProperty and redraw the viewer.
    void ShowProperties();
    void RefreshPropertyValues();
    qcfViewItem* PropertyItem() const;
    QString m_projectName;
    QString m_projectFile;
    qcfProjectTreeView* projectTree = nullptr;
    QtTreePropertyBrowser* m_propertyBrowser = nullptr;
    QtVariantPropertyManager* m_propertyManager = nullptr;
    QtVariantEditorFactory* m_propertyFactory = nullptr;
    std::map<QtProperty*, std::string> m_propertyKeys;
    QPersistentModelIndex m_propertyIndex;
    bool m_propertyUpdating = false;
	std::shared_ptr<qcfProjectViewModel> m_projectViewModel;
    QStandardItemModel* m_treeModel = nullptr;
	qcfViewer* m_viewer = nullptr;
	std::unique_ptr<UserActionController> m_userActionController;
};
