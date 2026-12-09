#pragma once
#include <set>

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
#include "qcfTransferType.h"
#include "qcfSection.h"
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
	// Shows the project: builds the tree from it and draws it.
	void SetProject(std::shared_ptr<qcfProject> project);
	const std::shared_ptr<qcfProject>& Project() const { return m_project; }
	// Shows the parts cut in half, seen from the front.
	void SetSectionView(bool on);
	// Station volumes under the station numbers in the viewer.
	void SetShowVolumes(bool on);
	// The volume charts dock on the right.
	void SetChartsVisible(bool on);
	// Ø / SW dimensions of the section view top views.
	void SetShowDimensions(bool on);
	// Appends a station (copy of the last one).
	void AddStation();
	// Camera straight at the X-Z plane, everything in view.
	void FrontView();
	// Standard views; the camera sits on the named side.
	enum class StandardView { Front, Back, Left, Right, Top, Bottom, Isometric };
	void SetStandardView(StandardView view);
	// Selected stations take the volume of station 0.
	// Opens the Match Volume form (master / slave station).
	void MatchVolume();
	// For the form: highlight master and slave in their colours (null:
	// none), back to the selection highlight, and the match itself.
	void ShowMatchHighlight(const qcfStation* master, const qcfStation* slave);
	void ClearMatchHighlight();
	bool ApplyMatchVolume(qcfStation* slave, const qcfStation* master);
	// Transfer type of the selected stations: false if no station is
	// selected; mixed when they differ.
	bool SelectedTransfer(qcfTransferType& transfer, bool& mixed) const;
	// Moves the one selected station or section up (-1) or down (+1) in
	// its list; CanMoveSelected says whether that is possible.
	bool CanMoveSelected(int delta) const;
	// Default station names numbered in order again (undoable).
	void RenumberStations();
	void MoveSelected(int delta);
	// Sets the transfer type of every selected station.
	void SetSelectedTransfer(qcfTransferType transfer);
	// Unsaved changes: the project differs from what was last saved (or
	// opened / created). MarkSaved takes the current state as saved.
	bool IsModified() const { return m_modified; }
	// Undo / redo of project edits (whole-project snapshots).
	bool CanUndo() const { return !m_undo.empty(); }
	bool CanRedo() const { return !m_redo.empty(); }
	void Undo();
	void Redo();
	// Check actions that show and hide the panels (not the charts, which
	// have their own ribbon button).
	QList<QAction*> PanelActions() const;
	void MarkSaved();
signals:
	// The selection or a value of the selected item changed.
	void selectionStateChanged();
	void modifiedChanged(bool modified);
	void undoStateChanged();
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
    // Selects the section (or the station) under a clicked point.
    void SelectAt(double x, double y, double z, bool addToSelection);
    QString m_projectName;
    QString m_projectFile;
    qcfProjectTreeView* projectTree = nullptr;
    QtTreePropertyBrowser* m_propertyBrowser = nullptr;
    QtVariantPropertyManager* m_propertyManager = nullptr;
    QtVariantEditorFactory* m_propertyFactory = nullptr;
    std::map<QtProperty*, std::string> m_propertyKeys;
    QPersistentModelIndex m_propertyIndex;
    // Several items selected: the grid shows their common rows and an edit
    // goes to all of them.
    QList<QPersistentModelIndex> m_propertyIndexes;
    // The rows shown for the current selection (one item or the common
    // rows of several); mixed lists keys whose values differ.
    qcfPropertyList PropertyRows(std::set<std::string>& mixed) const;
    std::vector<qcfViewItem*> PropertyItems() const;
    class QDockWidget* m_chartsDock = nullptr;
    class qcfVolumeCharts* m_charts = nullptr;
    void UpdateCharts();
    // Handle drag / value box of the selected section.
    qcfSectionHandle m_handle;
    bool m_handleActive = false;
    double m_pendingValue = 0.0;
    bool m_applyQueued = false;
    bool m_dragging = false;
    QByteArray m_savedState;   // the project as JSON when last saved
    // Undo history: states before each edit, the current state, and the
    // states undone (for redo).
    std::vector<QByteArray> m_undo;
    std::vector<QByteArray> m_redo;
    QByteArray m_current;
    void RestoreState(const QByteArray& state);
    bool m_modified = false;
    void UpdateModified();
    // Moves a station or section item (and its model object) to newRow.
    bool MoveRow(QStandardItem* item, int newRow);
    // Moves or copies a section item into the stack of targetGroup at row.
    bool MoveSectionTo(QStandardItem* item, QStandardItem* targetGroup, int row, bool copy);
    // Several stations, or several sections, dropped together: moved (or
    // the sections copied) to insertRow of target, keeping their order;
    // one redraw, one undo step.
    void DropItems(const QList<QStandardItem*>& items, QStandardItem* target, int insertRow, bool copy);
    void OnHandlePressed(int index);
    void OnHandleDragged(int index, double offset);
    void OnHandleReleased(int index);
    void ApplyHandleValue(double value, bool focusBox);
    bool HandleParameter(qcfSectionParameter& parameter) const;
    bool m_propertyUpdating = false;
    // Rows whose values differ, as the grid shows them now.
    std::set<std::string> m_propertyMixed;
    // Rebuilds the grid once control is back in the event loop: an editor
    // of the grid may be the one that started the change.
    void QueueShowProperties();
    bool m_showPropertiesQueued = false;
	std::shared_ptr<qcfProject> m_project;      // document model, owned here
	qcfProjectViewModel* m_projectItem = nullptr; // owned by m_treeModel
    QStandardItemModel* m_treeModel = nullptr;
	qcfViewer* m_viewer = nullptr;
	std::unique_ptr<UserActionController> m_userActionController;
};
