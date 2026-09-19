#pragma once
#include <vector>
#include <qcfViewItem.h>
#include <algorithm>
#include <QObject>
#include <QMenu>
#include "qcfProjectViewModel.h"
#include "qcfViewer.h"
class UserActionController : public QObject
{  Q_OBJECT
	public:
		explicit UserActionController(QObject* parent = nullptr);
		~UserActionController() override;
		std::vector<qcfViewItem*>& GetSelectedItems();
		std::vector<qcfCommandType> GetCommonCommands();
		void ShowContextMenu(QMenu& menu);
		void SetViewer(qcfViewer* viewer) { m_viewer=viewer; }
		void SetProject(qcfProjectViewModel* project) { m_project = project; }
		void UpdateGeometry();
private:
	qcfViewer* m_viewer;
	qcfProjectViewModel* m_project;
	std::vector<qcfViewItem*> m_selectedItems;
	QAction* m_addStationAction;
	QAction* m_deleteItemAction;
	QAction* m_addCircularSection;
	QAction* m_addTrapezoidalSection;
	QAction* m_addHexagonSection;
private slots:
	void onAddStation();
	void onDeleteItem();
	void onAddSection();	
};

