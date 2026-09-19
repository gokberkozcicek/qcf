#pragma once
#include "qcfViewItem.h"
#include "qcfSection.h"
class qcfSectionViewModel :public qcfViewItem
{
	public:
		qcfSectionViewModel();
		~qcfSectionViewModel();
		qcfGeometry* Geometry() { return m_section->Geometry(); }
		void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
		std::vector<qcfCommandType> SupportedCommands() override;
		void Position(qcfPoint3D position)
		{
			m_section->Position(position);
		}
		void DefaultIcon() override {
			setIcon(QIcon(":/QCF/icons/hexagon.png"));
		}
protected:
	std::shared_ptr<qcfSection> m_section;
};

