#pragma once
#include "qcfViewItem.h"
#include "qcfSection.h"
class qcfSectionHeaderViewModel: public qcfViewItem
{
	public:
		qcfSectionHeaderViewModel();
		~qcfSectionHeaderViewModel();
		void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
		std::vector<qcfCommandType> SupportedCommands() override;
		std::vector<qcfGeometry*> GetSectionGeometries();
		TopoDS_Shape GetCompoundShape();
		// Stacks the sections along Z starting at position + initialOffset.
		// reverse == false grows towards +Z, reverse == true towards -Z.
		virtual void Position(qcfPoint3D position, bool reverse, double initialOffset);
		double TotalHeight() const;
		double TotalVolume() const;
		qcfPropertyList Properties() override;
protected:
	qcfPoint3D m_position;
};

