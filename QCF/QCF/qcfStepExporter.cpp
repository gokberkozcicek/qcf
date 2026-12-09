#include "qcfStepExporter.h"

#include "qcfProject.h"

#include <BRep_Builder.hxx>
#include <IFSelect_ReturnStatus.hxx>
#include <Quantity_Color.hxx>
#include <STEPCAFControl_Writer.hxx>
#include <STEPControl_StepModelType.hxx>
#include <Standard_Failure.hxx>
#include <TCollection_ExtendedString.hxx>
#include <TDF_Label.hxx>
#include <TDataStd_Name.hxx>
#include <TDocStd_Document.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS_Compound.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

namespace
{
    void SetError(QString* error, const QString& text)
    {
        if (error)
            *error = text;
    }

    void Name(const TDF_Label& label, const std::string& name)
    {
        TDataStd_Name::Set(label, TCollection_ExtendedString(name.c_str(), Standard_True));
    }
}

bool qcfStepExporter::Export(const qcfProject& project, const QString& fileName, QString* error)
{
    try
    {
        Handle(TDocStd_Document) document;
        XCAFApp_Application::GetApplication()->NewDocument("MDTV-XCAF", document);
        Handle(XCAFDoc_ShapeTool) shapes = XCAFDoc_DocumentTool::ShapeTool(document->Main());
        Handle(XCAFDoc_ColorTool) colors = XCAFDoc_DocumentTool::ColorTool(document->Main());

        const std::string projectName = project.Name().empty() ? std::string("Forging sequence") : project.Name();
        const TDF_Label root = shapes->NewShape();
        Name(root, projectName);

        const Quantity_Color workColor(0.70, 0.75, 0.80, Quantity_TOC_RGB);

        int stationCount = 0;
        for (const auto& station : project.Stations())
        {
            ++stationCount;
            const std::string stationName = station->Name().empty()
                ? "Station " + std::to_string(stationCount - 1) : station->Name();
            // One part per station: the work piece after the punch and die cut.
            if (station->Shape().IsNull())
                continue;
            const TDF_Label part = shapes->AddShape(station->Shape(), Standard_False);
            Name(part, stationName);
            colors->SetColor(part, workColor, XCAFDoc_ColorSurf);
            const TDF_Label component = shapes->AddComponent(root, part, TopLoc_Location());
            Name(component, stationName);
        }
        if (stationCount == 0)
        {
            SetError(error, "The project has no stations.");
            return false;
        }
        shapes->UpdateAssemblies();

        STEPCAFControl_Writer writer;
        writer.SetColorMode(Standard_True);
        writer.SetNameMode(Standard_True);
        if (!writer.Transfer(document, STEPControl_AsIs))
        {
            SetError(error, "The geometry could not be converted to STEP.");
            return false;
        }
        const QByteArray path = fileName.toLocal8Bit();
        if (writer.Write(path.constData()) != IFSelect_RetDone)
        {
            SetError(error, "The STEP file could not be written.");
            return false;
        }
        return true;
    }
    catch (const Standard_Failure& failure)
    {
        SetError(error, QString("OCCT error: %1").arg(failure.GetMessageString()));
        return false;
    }
}
