#pragma once
#include <memory>
#include "qcfViewItem.h"
#include "qcfProject.h"

// Root tree item. The data lives in qcfProject (document model); the item
// tree is built from it and kept in step by the commands.
class qcfProjectViewModel : public qcfViewItem
{
public:
	explicit qcfProjectViewModel(std::shared_ptr<qcfProject> project);
	~qcfProjectViewModel() override;

	const std::shared_ptr<qcfProject>& Project() const { return m_project; }
	void CreateStation();
	// Copies the station (document and tree) and puts the copy after it.
	void DuplicateStation(const std::shared_ptr<qcfStation>& station);
	std::vector<qcfCommandType> SupportedCommands() override;
	void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
	qcfPropertyList Properties() override;
	bool SetProperty(const std::string& key, const QVariant& value) override;
	void DefaultIcon() override {
		setIcon(QIcon(":/QCF/icons/folder.png"));
	}

private:
	std::shared_ptr<qcfProject> m_project;
};
