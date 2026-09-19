#include "qcfDieSectionsHeaderViewModel.h"

qcfDieSectionsHeaderViewModel::qcfDieSectionsHeaderViewModel()
{
	Name("Die Sections");
	DefaultIcon();
}

qcfDieSectionsHeaderViewModel::~qcfDieSectionsHeaderViewModel()
{
}

std::vector<qcfCommandType> qcfDieSectionsHeaderViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{
		qcfCommandType::AddCircularSection,
		qcfCommandType::AddRectangularSection,
		qcfCommandType::AddHexagonSection
	};
}
