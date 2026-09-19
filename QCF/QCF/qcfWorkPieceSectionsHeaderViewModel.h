#pragma once
#include "qcfSectionViewModel.h"
#include "qcfSectionHeaderViewModel.h"

class qcfWorkPieceSectionsHeaderViewModel :public qcfSectionHeaderViewModel
{
public:
		qcfWorkPieceSectionsHeaderViewModel();
		~qcfWorkPieceSectionsHeaderViewModel();
		double GetWorkpieceHeight();
		void DefaultIcon() override {
			setIcon(QIcon(":/QCF/icons/workPiece.png"));
		}
};

