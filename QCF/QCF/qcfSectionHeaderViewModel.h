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
		virtual void Position(qcfPoint3D position,bool reverse, double initialOffset);
		void RecalculatePosition();
protected:
	qcfPoint3D m_position;
	bool m_direction=false;
};

