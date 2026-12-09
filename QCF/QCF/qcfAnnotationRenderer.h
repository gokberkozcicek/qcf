#pragma once
#include <map>
#include <vector>
#include <utility>
#include <TopoDS_Shape.hxx>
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
	// Section view: above each station number, the station seen from the
	// top (along -Z, hidden lines removed), drawn in the X-Z plane, with
	// every circle's diameter (stacked above) and every straight edge
	// (SW, W, D, D-cut flat) dimensioned beside it, rotation included.
	void DrawTopViews(const qcfProject* project);
	// Section view: dimensions on the cut side views of the work pieces:
	// each section's height (chained on the left, with the total), and its
	// diameter or wrench size across it, with the value on the right.
	void DrawSideDimensions(const qcfProject* project);
	int StationFontSize = 40;
	// Writes each station's volume under its number.
	bool ShowVolumes = false;
	// Section view: draw the dimensions.
	bool ShowDimensions = true;

	// Top view lines of a station (u, v relative to its axis), kept while
	// its shape is the same.
	struct TopViewCache
	{
		TopoDS_Shape shape;
		double deflection = 0.0;
		std::vector<std::vector<std::pair<double, double>>> visible;
		std::vector<std::vector<std::pair<double, double>>> hidden;
	};
	std::map<const class qcfStation*, TopViewCache> m_topViewCache;
	int VolumeFontSize = 18;
};

