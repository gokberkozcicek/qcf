#pragma once
#include "qcfCustomRenderer.h"
#include "qcfProject.h"
class qcfAnnotationRenderer:public qcfCustomRenderer
{
public:
	qcfAnnotationRenderer();
	~qcfAnnotationRenderer();
	void DrawStationNumbers(const qcfProject* project);
	// An arrow from each station to the next one, at the height of the
	// station numbers: straight for a direct transfer, an arc for a
	// rotated (turned over) transfer.
	void DrawTransferArrows(const qcfProject* project);
	int StationFontSize = 40;
	// Writes each station's volume under its number.
	bool ShowVolumes = false;
	int VolumeFontSize = 18;
};

