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
		void Direction(const gp_Dir& direction)
		{
			m_section->Direction(direction);
		}
		double Height() const { return m_section->Height(); }
		double Volume() const { return m_section->Volume(); }
		qcfPropertyList Properties() override;
		bool SetProperty(const std::string& key, const QVariant& value) override;
		void DefaultIcon() override {
			setIcon(QIcon(":/QCF/icons/hexagon.png"));
		}
protected:
	std::shared_ptr<qcfSection> m_section;
};

