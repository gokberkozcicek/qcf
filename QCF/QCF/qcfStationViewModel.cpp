#include "qcfStationViewModel.h"
#include "BRepAlgoAPI_Cut.hxx"
qcfStationViewModel::qcfStationViewModel()
{
	Name("New Station");
	setText("New Station");
    TransferType = qcfTransferType::Direct;
	// 2. Alt baþlýklarý ham pointer olarak oluþturun
	m_punchSectionsHeader = new qcfPunchSectionsHeaderViewModel();
	m_workPieceSectionsHeader = new qcfWorkPieceSectionsHeaderViewModel();
	m_dieSectionsHeader = new qcfDieSectionsHeaderViewModel();

	AddChild(m_punchSectionsHeader);
	AddChild(m_workPieceSectionsHeader);
	AddChild(m_dieSectionsHeader);
    DefaultIcon();
}

qcfStationViewModel::~qcfStationViewModel()
{
}

std::vector<qcfCommandType> qcfStationViewModel::SupportedCommands()
{
	return std::vector<qcfCommandType>{qcfCommandType::DeleteItem};
}

void qcfStationViewModel::ExecuteCommand(qcfCommandType command, qcfViewItem* item)
{
    if (command == qcfCommandType::DeleteItem)
    {
		DeleteItem(item);
    }
}

TopoDS_Shape qcfStationViewModel::GetUnionShape()
{
    
    TopoDS_Shape workPiece =m_workPieceSectionsHeader->GetCompoundShape();

    TopoDS_Shape punch =m_punchSectionsHeader->GetCompoundShape();

    TopoDS_Shape die =m_dieSectionsHeader->GetCompoundShape();

    // An empty compound (all work piece sections deleted) is not IsNull().
    if (workPiece.IsNull() || m_workPieceSectionsHeader->rowCount() == 0)
        return TopoDS_Shape();

    if (!punch.IsNull())
    {
        BRepAlgoAPI_Cut cut(workPiece, punch);

        if (!cut.IsDone())
            return TopoDS_Shape();

        workPiece = cut.Shape();
    }

    if (!die.IsNull())
    {
        BRepAlgoAPI_Cut cut(workPiece, die);

        if (!cut.IsDone())
            return TopoDS_Shape();

        workPiece = cut.Shape();
    }

    return workPiece;
}
