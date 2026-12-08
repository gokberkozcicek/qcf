#pragma once
#include <memory>
#include "qcfViewItem.h"
#include "qcfSection.h"
#include "qcfSectionRole.h"

class qcfStation;

// Tree item for one section (work piece, punch or die). The data lives in the qcfSection
// (document model); this item only shows and edits it.
class qcfSectionViewModel : public qcfViewItem
{
public:
	qcfSectionViewModel(std::shared_ptr<qcfSection> section, std::shared_ptr<qcfStation> station,
		qcfSectionRole role = qcfSectionRole::WorkPiece);
	~qcfSectionViewModel() override;

	const std::shared_ptr<qcfSection>& Section() const { return m_section; }
	void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
	std::vector<qcfCommandType> SupportedCommands() override;
	qcfPropertyList Properties() override;
	bool SetProperty(const std::string& key, const QVariant& value) override;
	void DefaultIcon() override;
	TopoDS_Shape HighlightShape() const override;
	qcfSectionRole Role() const { return m_role; }
	std::shared_ptr<qcfStation> Station() const { return m_station.lock(); }

private:
	std::shared_ptr<qcfSection> m_section;
	std::weak_ptr<qcfStation> m_station;
	qcfSectionRole m_role;
};
