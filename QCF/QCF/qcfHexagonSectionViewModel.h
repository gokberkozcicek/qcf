#pragma once
#include "qcfSectionViewModel.h"
#include "qcfHexagonSection.h"
class qcfHexagonSectionViewModel:public qcfSectionViewModel
{
public:
	qcfHexagonSectionViewModel();
	~qcfHexagonSectionViewModel();
	void DefaultIcon() override {
		setIcon(QIcon(":/QCF/icons/hexagon.png"));
	}
};

