#pragma once
#include <vector>
#include <qcfViewItem.h>
#include <algorithm>
#include <QObject>
#include <QMenu>
class UserActionController : public QObject
{  Q_OBJECT
	public:
		explicit UserActionController(QObject* parent = nullptr);
		~UserActionController() override;
		std::vector<qcfViewItem*>& GetSelectedItems();
		std::vector<qcfCommandType> GetCommonCommands();
		void ShowContextMenu(QMenu& menu);
private:
	std::vector<qcfViewItem*> m_selectedItems;
	QAction* m_addStationAction;
private slots:
	void onAddStation();
};

