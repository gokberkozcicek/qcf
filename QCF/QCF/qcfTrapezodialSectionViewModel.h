#pragma once
#include "qcfSectionViewModel.h"
#include "qcfTrapezodialSection.h"
class qcfTrapezoidalSectionViewModel:public qcfSectionViewModel
{
public:
	qcfTrapezoidalSectionViewModel();
	~qcfTrapezoidalSectionViewModel();
	void DefaultIcon() override {
		setIcon(QIcon(":/QCF/icons/rectangular.png"));
	}
};

