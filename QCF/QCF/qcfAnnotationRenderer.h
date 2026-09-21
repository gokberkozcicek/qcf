#pragma once
#include "qcfCustomRenderer.h"
#include <qcfProjectViewModel.h>
class qcfAnnotationRenderer:public qcfCustomRenderer
{
public:
	qcfAnnotationRenderer();
	~qcfAnnotationRenderer();
	void DrawStationNumbers(qcfProjectViewModel* project);
	int StationFontSize = 40;
};

