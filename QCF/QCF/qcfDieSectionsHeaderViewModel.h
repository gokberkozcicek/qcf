#pragma once
#include "qcfSectionHeaderViewModel.h"
class qcfDieSectionsHeaderViewModel :public qcfSectionHeaderViewModel
{
	public:
		qcfDieSectionsHeaderViewModel();
		~qcfDieSectionsHeaderViewModel();
		void DefaultIcon() override {
			setIcon(QIcon(":/QCF/icons/anvil.png"));
		}
		std::vector<qcfCommandType> SupportedCommands() override;
};

