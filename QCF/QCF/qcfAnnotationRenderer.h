#pragma once
#include "qcfCustomRenderer.h"
#include "qcfProject.h"
class qcfAnnotationRenderer:public qcfCustomRenderer
{
public:
	qcfAnnotationRenderer();
	~qcfAnnotationRenderer();
	void DrawStationNumbers(const qcfProject* project);
	int StationFontSize = 40;
};

