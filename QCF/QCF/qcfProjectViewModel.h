#pragma once
#include "qcfViewItem.h"
#include "qcfStationViewModel.h"
class qcfProjectViewModel:public qcfViewItem
{
public:
	qcfProjectViewModel();
	~qcfProjectViewModel();
	void CreateStation();
	std::vector<qcfCommandType> SupportedCommands()  override;
	void ExecuteCommand(qcfCommandType command, qcfViewItem* item) override;
	std::vector<qcfStationViewModel*> GetStations();
	double DistanceBetweenStations() const { return m_distanceBetweenStations; }
	void RenumberStations();
	void RecalculatePositions();
	qcfPropertyList Properties() override;
	bool SetProperty(const std::string& key, const QVariant& value) override;
	void DefaultIcon() override {
		setIcon(QIcon(":/QCF/icons/folder.png"));
	}
private:
	double m_distanceBetweenStations = 20.0;

};

