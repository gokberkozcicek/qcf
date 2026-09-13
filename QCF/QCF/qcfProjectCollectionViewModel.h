#pragma once
#include <iostream>
#include <vector>
#include <memory>
#include "qcfProjectViewModel.h"
#include <QString>
class qcfProjectCollectionViewModel
{
public:
	qcfProjectCollectionViewModel();
	~qcfProjectCollectionViewModel();
	std::shared_ptr<qcfProjectViewModel> CreateNewProject(const QString& projectName);
private:
	std::vector<std::shared_ptr<qcfProjectViewModel>> m_projects;
};

