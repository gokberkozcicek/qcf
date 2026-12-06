#include "qcfSectionHeaderViewModel.h"
#include "qcfSectionViewModel.h"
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
void qcfSectionHeaderViewModel::Position(qcfPoint3D position, bool reverse, double initialOffset)
{
	m_position = position;

	// A zero vector here would make gp_Dir throw Standard_ConstructionError.
	const double sign = reverse ? -1.0 : 1.0;
	const gp_Dir direction(0.0, 0.0, sign);

	// The offset is applied once, before the first section.
	qcfPoint3D currentPosition = m_position;
	currentPosition.SetZ(currentPosition.Z() + sign * initialOffset);

	for (int i = 0; i < rowCount(); ++i)
	{
		auto* section =
			dynamic_cast<qcfSectionViewModel*>(child(i));

		if (!section)
			continue;

		// Direction first, so the shape is built with the right axis.
		section->Direction(direction);
		section->Position(currentPosition);

		// Move to the start of the next section
		currentPosition.SetZ(
			currentPosition.Z() + sign * section->Height()
		);
	}
}

double qcfSectionHeaderViewModel::TotalHeight() const
{
	double height = 0.0;

	for (int i = 0; i < rowCount(); ++i)
	{
		if (auto* section = dynamic_cast<qcfSectionViewModel*>(child(i)))
		{
			height += section->Height();
		}
	}
	return height;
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

double qcfSectionHeaderViewModel::TotalVolume() const
{
	double volume = 0.0;

	for (int i = 0; i < rowCount(); ++i)
	{
		if (auto* section = dynamic_cast<qcfSectionViewModel*>(child(i)))
		{
			volume += section->Volume();
		}
	}
	return volume;
}

qcfPropertyList qcfSectionHeaderViewModel::Properties()
{
	return {
		qcfProperty::Text("name", "General", "Name", text(), false),
		qcfProperty::Number("count", "Result", "Sections", rowCount(), false, 0, 1e6, 0),
		qcfProperty::Number("height", "Result", "Height (mm)", TotalHeight(), false),
		qcfProperty::Number("volume", "Result", "Volume (mm³)", TotalVolume(), false),
	};
}
