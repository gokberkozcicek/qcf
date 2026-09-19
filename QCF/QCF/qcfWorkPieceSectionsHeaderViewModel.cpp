#include "qcfWorkPieceSectionsHeaderViewModel.h"
#include "qcfCircularSectionViewModel.h"
qcfWorkPieceSectionsHeaderViewModel::qcfWorkPieceSectionsHeaderViewModel()
{
	Name("Work Piece Sections");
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
	double height = 0;


	for (int i = 0; i < rowCount(); ++i)
	{
		QStandardItem* item = child(i);

		if (auto* section = dynamic_cast<qcfSectionViewModel*>(item))
		{
			height+=section->Geometry()->Height();
		}
	}
	return height;
}
