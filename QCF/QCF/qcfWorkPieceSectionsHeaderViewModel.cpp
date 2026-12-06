#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfCircularSectionViewModel.h"
qcfWorkPieceSectionsHeaderViewModel::qcfWorkPieceSectionsHeaderViewModel()
{
	Name("Work Piece");
	qcfCircularSectionViewModel* newSection = new qcfCircularSectionViewModel();
	newSection->Position(m_position);
	AddChild(newSection);
	DefaultIcon();
}

qcfWorkPieceSectionsHeaderViewModel::~qcfWorkPieceSectionsHeaderViewModel()
{
}

double qcfWorkPieceSectionsHeaderViewModel::GetWorkpieceHeight()
{
	return TotalHeight();
}
