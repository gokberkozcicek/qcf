#include "qcfProjectCollectionViewModel.h"

qcfProjectCollectionViewModel::qcfProjectCollectionViewModel()
{
}

qcfProjectCollectionViewModel::~qcfProjectCollectionViewModel()
{
}

std::shared_ptr<qcfProjectViewModel> qcfProjectCollectionViewModel::CreateNewProject(const QString& projectName)
{
	std::shared_ptr<qcfProjectViewModel> newProject = std::make_shared<qcfProjectViewModel>();
	newProject->Name(projectName.toStdString());
	m_projects.push_back(newProject);
	return newProject;
}
