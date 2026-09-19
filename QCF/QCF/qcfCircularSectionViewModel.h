#pragma once
#include "qcfSectionViewModel.h"
#include "qcfCircularSection.h"
class qcfCircularSectionViewModel:public qcfSectionViewModel
{
public:
	qcfCircularSectionViewModel();
	~qcfCircularSectionViewModel();
	void DefaultIcon() override {
		setIcon(QIcon(":/QCF/icons/circular.png"));
	}
};

