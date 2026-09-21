#include "qcfSectionHeaderViewModel.h"
#include "qcfSectionViewModel.h"
#include "qcfDieSectionsHeaderViewModel.h"
#include "qcfCircularSectionViewModel.h"
#include "qcfTrapezodialSectionViewModel.h"
#include "qcfHexagonSectionViewModel.h"
qcfSectionHeaderViewModel::qcfSectionHeaderViewModel()
{
	
}

qcfSectionHeaderViewModel::~qcfSectionHeaderViewModel()
{
}

void qcfSectionHeaderViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
	if (command==qcfCommandType::AddCircularSection)
	{
		qcfCircularSectionViewModel* newSection = new qcfCircularSectionViewModel();
		newSection->Position(m_position);
		AddChild(newSection);
		
	}
	else if (command == qcfCommandType::AddTrapezoidalSection)
	{
		qcfTrapezoidalSectionViewModel* newSection = new qcfTrapezoidalSectionViewModel();
		newSection->Position(m_position);
		AddChild(newSection);
	}
	else if (command == qcfCommandType::AddHexagonSection)
	{
		qcfHexagonSectionViewModel* newSection = new qcfHexagonSectionViewModel();
		newSection->Position(m_position);
		AddChild(newSection);
	}
	RecalculatePosition();
}

std::vector<qcfCommandType> qcfSectionHeaderViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{
			qcfCommandType::AddCircularSection,
			qcfCommandType::AddTrapezoidalSection,
			qcfCommandType::AddHexagonSection
	};
}


std::vector<qcfGeometry*> qcfSectionHeaderViewModel::GetSectionGeometries()
{
	std::vector<qcfGeometry*> geometries;

	for (int i = 0; i < rowCount(); ++i)
	{
		QStandardItem* item = child(i);

		if (auto* section = dynamic_cast<qcfSectionViewModel*>(item))
		{
			geometries.push_back(section->Geometry());
		}
	}
	return geometries;
}
void qcfSectionHeaderViewModel::Position(qcfPoint3D position, bool reverse,double initialOffset) {
	
	m_position = position;
	int zVal = reverse;
	gp_Vec vector(0, 0, zVal);

	qcfPoint3D currentPosition = m_position;

	for (int i = 0; i < rowCount(); ++i)
	{
		QStandardItem* item = child(i);

		auto* section =
			dynamic_cast<qcfSectionViewModel*>(item);

		if (!section)
			continue;

		// Current section position
		section->Position(currentPosition);
		section->Geometry()->Direction(vector);
		// Get current section height
		double height = section->Geometry()->Height();

		// Move to the position of the next section
		currentPosition.SetZ(
			currentPosition.Z() +
			(height + initialOffset)
		);
	}
}

void qcfSectionHeaderViewModel::RecalculatePosition()
{
	double height = 0.0;
	double direction = 1;

	if (m_direction)
	{
		direction = -1;
	}

	for (int i = 0; i < rowCount(); ++i)
	{
		QStandardItem* item = child(i);

		if (auto* section = dynamic_cast<qcfSectionViewModel*>(item))
		{
			qcfPoint3D point = m_position;
			point.SetZ(height);
			height += ((section->Geometry()->Height())* direction);
		}
	}
}

TopoDS_Shape qcfSectionHeaderViewModel::GetCompoundShape()
{

	TopoDS_Compound compound;
	BRep_Builder builder;
	builder.MakeCompound(compound);
	for (auto geometry : GetSectionGeometries())
	{
		builder.Add(compound, geometry->GetShape());
	}
	
	return compound;
}

