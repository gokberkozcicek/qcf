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

    TopoDS_Shape Compound(const std::vector<std::shared_ptr<qcfSection>>& sections)
    {
        TopoDS_Compound compound;
        BRep_Builder builder;
        builder.MakeCompound(compound);
        bool any = false;
        for (const auto& section : sections)
        {
            const TopoDS_Shape& shape = section->Geometry()->GetShape();
            if (!shape.IsNull())
            {
                builder.Add(compound, shape);
                any = true;
            }
        }
        return any ? TopoDS_Shape(compound) : TopoDS_Shape();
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
        const Quantity_Color punchColor(0.85, 0.55, 0.25, Quantity_TOC_RGB);
        const Quantity_Color dieColor(0.35, 0.55, 0.80, Quantity_TOC_RGB);

        int stationCount = 0;
        for (const auto& station : project.Stations())
        {
            ++stationCount;
            const std::string stationName = station->Name().empty()
                ? "Station " + std::to_string(stationCount) : station->Name();
            const TDF_Label assembly = shapes->NewShape();
            Name(assembly, stationName);

            auto addPart = [&](const TopoDS_Shape& shape, const std::string& part, const Quantity_Color& color)
            {
                if (shape.IsNull())
                    return;
                const TDF_Label label = shapes->AddShape(shape, Standard_False);
                Name(label, stationName + " " + part);
                colors->SetColor(label, color, XCAFDoc_ColorSurf);
                const TDF_Label component = shapes->AddComponent(assembly, label, TopLoc_Location());
                Name(component, part);
            };
            addPart(station->Shape(), "work piece", workColor);
            addPart(Compound(station->Sections(qcfSectionRole::Punch)), "punch", punchColor);
            addPart(Compound(station->Sections(qcfSectionRole::Die)), "die", dieColor);

            const TDF_Label component = shapes->AddComponent(root, assembly, TopLoc_Location());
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
