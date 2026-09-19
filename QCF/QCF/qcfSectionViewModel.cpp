#include "qcfSectionViewModel.h"
#include "BRepPrimAPI_MakeBox.hxx"
#include "qcfCircularSection.h"
qcfSectionViewModel::qcfSectionViewModel()
{
	Name("Cylinder");
	m_section = std::make_shared<qcfCircularSection>();
	DefaultIcon();
}

qcfSectionViewModel::~qcfSectionViewModel()
{

}

void qcfSectionViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	if (command==qcfCommandType::DeleteItem)
	{
		DeleteItem(this);
	}
}

std::vector<qcfCommandType> qcfSectionViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{qcfCommandType::DeleteItem};
}
