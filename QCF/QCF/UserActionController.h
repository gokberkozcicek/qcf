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
	void ExecuteOnSelection(qcfCommandType command);
	qcfViewer* m_viewer = nullptr;
	qcfProjectViewModel* m_project = nullptr;
	std::vector<qcfViewItem*> m_selectedItems;
	QAction* m_addStationAction;
	QAction* m_deleteItemAction;
	QAction* m_addCircularSectionAction;
	QAction* m_addTrapezoidalSectionAction;
	QAction* m_addHexagonSectionAction;
private slots:
	void onAddStation();
	void onDeleteItem();
	void onAddCircularSection();
	void onAddHexagonSection();
	void onAddTrapezoidalSection();
};

