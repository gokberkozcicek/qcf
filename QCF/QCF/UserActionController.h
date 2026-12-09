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
		// Recomputes station positions and redraws. resetCamera = false keeps
		// the view, e.g. while dimensions are edited in the property grid.
		void UpdateGeometry(bool resetCamera = true);
		// Highlights the selected items in the viewer.
		void UpdateHighlight();
	// Lays out and redraws one station only (fast, while dragging).
	void UpdateStation(qcfStation* station);
		// Appends a station (a copy of the last one) and redraws.
		void AddStation();
signals:
	// Emitted after every model change, once the view is redrawn.
	void ProjectChanged();
	// Match Volume chosen in the context menu: the window opens its form.
	void MatchVolumeRequested();
private:
	void ExecuteOnSelection(qcfCommandType command);
	// Adds a section of the type to every selected item.
	void AddSectionToSelection(const std::string& typeKey);
	qcfViewer* m_viewer = nullptr;
	qcfProjectViewModel* m_project = nullptr;
	std::vector<qcfViewItem*> m_selectedItems;
	QAction* m_addStationAction;
	QAction* m_deleteItemAction;
	QAction* m_duplicateStationAction;
	QAction* m_matchVolumeAction;
private slots:
	void onAddStation();
	void onDeleteItem();
	void onDuplicateStation();
public slots:
	// Selected stations get the volume of the station before them.
	void onMatchVolume();
	// The selection highlight again (after another highlight was shown).
	void RestoreHighlight() { UpdateHighlight(); }
};

