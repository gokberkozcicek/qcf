#include "qcfWorkPieceSectionsHeaderViewModel.h"

qcfWorkPieceSectionsHeaderViewModel::qcfWorkPieceSectionsHeaderViewModel()
{
	Name("Work Piece Sections");
	qcfSectionViewModel* dummySection = new qcfSectionViewModel();
	dummySection->Name("Cylinder");
	AddChild(dummySection);
}

qcfWorkPieceSectionsHeaderViewModel::~qcfWorkPieceSectionsHeaderViewModel()
{
}
