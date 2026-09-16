#include "qcfSectionViewModel.h"
#include "BRepPrimAPI_MakeBox.hxx"
qcfSectionViewModel::qcfSectionViewModel()
{
	Name("Cylinder Section");
	m_section = std::make_shared<qcfSection>();	
}

qcfSectionViewModel::~qcfSectionViewModel()
{

}
