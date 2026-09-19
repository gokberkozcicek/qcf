#pragma once
#include "qcfSectionHeaderViewModel.h"
class qcfPunchSectionsHeaderViewModel :public qcfSectionHeaderViewModel
{
public:
		qcfPunchSectionsHeaderViewModel();
		~qcfPunchSectionsHeaderViewModel();
		void DefaultIcon() override {
			setIcon(QIcon(":/QCF/icons/hammer.png"));
		}
};

