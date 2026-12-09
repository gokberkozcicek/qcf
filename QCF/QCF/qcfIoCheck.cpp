#include "qcfIoCheck.h"

#include "qcfProject.h"
#include "qcfProjectSerializer.h"
#include "qcfSectionFactory.h"
#include "qcfStepExporter.h"

#include <IFSelect_ReturnStatus.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <TDF_Label.hxx>
#include <TDF_LabelSequence.hxx>
#include <TDataStd_Name.hxx>
#include <TDocStd_Document.hxx>
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>

#include <QFile>
#include <QTextStream>

#include <cmath>
#include <map>

namespace
{
    // Values away from the defaults, including ones that only fit in a
    // certain order (small sizes before the values that limit them).
    const std::map<std::string, std::map<std::string, double>>& TestValues()
    {
        static const std::map<std::string, std::map<std::string, double>> values = {
            { "cylinder", { { "diameter", 7.5 }, { "height", 3.25 }, { "topTaper", 1 }, { "topTaperAngle", 25 },
                            { "topBaseDiameter", 5.5 }, { "bottomFillet", 1 }, { "bottomFilletRadius", 0.4 } } },
            { "cone", { { "height", 4.5 } } },
            { "pointedCone", { { "height", 3.5 } } },
            { "tippedCone", { { "height", 4.5 } } },
            { "hexagon", { { "sw", 8.0 }, { "height", 4.0 }, { "edgeRadius", 0.5 }, { "rotation", 15 },
                           { "bottomTaper", 1 }, { "bottomTaperAngle", 30 }, { "bottomBaseDiameter", 7.0 } } },
            { "rectangle", { { "width", 5.0 }, { "depth", 3.0 }, { "height", 2.0 }, { "edgeRadius", 0.5 }, { "rotation", 30 } } },
            { "torx", { { "outerDiameter", 6.0 }, { "innerDiameter", 5.0 }, { "height", 2.5 }, { "rotation", 10 } } },
            { "sphere", { { "sphereDiameter", 4.0 }, { "height", 3.0 }, { "domeAtStart", 1 } } },
            { "dCylinder", { { "diameter", 6.0 }, { "width", 4.0 }, { "height", 2.0 }, { "rotation", 90 } } },
        };
        return values;
    }

    // Sets the values the same way the property grid does, retrying the
    // ones refused because of a value set after them.
    void Apply(qcfSection& section, const std::map<std::string, double>& values)
    {
        for (int pass = 0; pass < 4; ++pass)
            for (const auto& [key, value] : values)
                section.SetParameter(key, value);
    }
}

bool qcfIoCheck::Run(const QString& reportFile)
{
    QFile file(reportFile);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    QTextStream out(&file);
    bool ok = true;

    // One station per role layout: every type in the work piece, plus a
    // punch and a die, with overlaps and a rotated transfer.
    qcfProject project;
    project.SetName("IO check");
    project.SetDistanceBetweenStations(42.0);
    auto station = std::make_shared<qcfStation>();
    station->SetName("Station A");
    station->SetTransfer(qcfTransferType::Rotate);
    station->SetOrder(qcfSectionRole::WorkPiece, qcfStackOrder::TopDown);
    station->SetOrder(qcfSectionRole::Punch, qcfStackOrder::BottomUp);
    double overlap = 0.0;
    for (const std::string& key : qcfSectionFactory::TypeKeys())
    {
        std::shared_ptr<qcfSection> section = qcfSectionFactory::Create(key);
        section->SetName("My " + key);
        auto values = TestValues().count(key) ? TestValues().at(key) : std::map<std::string, double>{};
        overlap += 0.1;
        values["overlap"] = overlap;
        Apply(*section, values);
        // Every test value must have been taken before saving.
        for (const auto& [parameterKey, value] : values)
        {
            bool found = false;
            for (const qcfSectionParameter& parameter : section->Parameters())
                if (parameter.key == parameterKey)
                {
                    found = true;
                    if (std::abs(parameter.value - value) > 1e-9)
                    {
                        out << "SETUP " << key.c_str() << "." << parameterKey.c_str() << " = " << parameter.value
                            << " (wanted " << value << ")\n";
                    }
                }
            if (!found)
                out << "SETUP " << key.c_str() << "." << parameterKey.c_str() << " not a parameter\n";
        }
        station->AddSection(section, qcfSectionRole::WorkPiece);
    }
    station->AddSection(qcfSectionFactory::Create("pointedCone"), qcfSectionRole::Punch);
    auto die = qcfSectionFactory::Create("hexagon");
    Apply(*die, { { "sw", 5.0 }, { "rotation", 45 } });
    station->AddSection(die, qcfSectionRole::Die);
    project.AddStation(station);

    // Save, load, compare.
    const QString path = reportFile + ".qcf";
    QString error;
    if (!qcfProjectSerializer::Save(project, path, &error))
    {
        out << "SAVE FAILED: " << error << "\n";
        return false;
    }
    std::shared_ptr<qcfProject> loaded = qcfProjectSerializer::Load(path, &error);
    if (!loaded)
    {
        out << "LOAD FAILED: " << error << "\n";
        return false;
    }

    if (loaded->Name() != project.Name() || std::abs(loaded->DistanceBetweenStations() - 42.0) > 1e-9)
    {
        out << "MISMATCH project name or distance\n";
        ok = false;
    }
    if (loaded->Stations().size() != project.Stations().size())
    {
        out << "MISMATCH station count\n";
        return false;
    }
    for (size_t s = 0; s < project.Stations().size(); ++s)
    {
        const auto& a = project.Stations()[s];
        const auto& b = loaded->Stations()[s];
        if (a->Name() != b->Name() || a->Transfer() != b->Transfer() ||
            a->Order(qcfSectionRole::WorkPiece) != b->Order(qcfSectionRole::WorkPiece) ||
            a->Order(qcfSectionRole::Punch) != b->Order(qcfSectionRole::Punch) ||
            a->Order(qcfSectionRole::Die) != b->Order(qcfSectionRole::Die))
        {
            out << "MISMATCH station " << s << " name/transfer/order\n";
            ok = false;
        }
        for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        {
            const auto& as = a->Sections(role);
            const auto& bs = b->Sections(role);
            if (as.size() != bs.size())
            {
                out << "MISMATCH section count, role " << static_cast<int>(role) << "\n";
                ok = false;
                continue;
            }
            for (size_t i = 0; i < as.size(); ++i)
            {
                const qcfSection& x = *as[i];
                const qcfSection& y = *bs[i];
                const QString label = QString::fromStdString(x.TypeKey());
                if (x.TypeKey() != y.TypeKey() || x.Name() != y.Name())
                {
                    out << "MISMATCH " << label << " type/name\n";
                    ok = false;
                }
                const auto px = x.Parameters();
                const auto py = y.Parameters();
                if (px.size() != py.size())
                {
                    out << "MISMATCH " << label << " parameter count " << px.size() << " vs " << py.size() << "\n";
                    ok = false;
                }
                int checked = 0;
                for (const qcfSectionParameter& p : px)
                {
                    bool found = false;
                    for (const qcfSectionParameter& q : py)
                        if (q.key == p.key)
                        {
                            found = true;
                            ++checked;
                            if (std::abs(p.value - q.value) > 1e-9)
                            {
                                out << "MISMATCH " << label << "." << p.key.c_str() << " " << p.value << " -> " << q.value << "\n";
                                ok = false;
                            }
                        }
                    if (!found)
                    {
                        out << "MISSING " << label << "." << p.key.c_str() << "\n";
                        ok = false;
                    }
                }
                if (std::abs(x.Volume() - y.Volume()) > 1e-6 * std::max(1.0, x.Volume()))
                {
                    out << "MISMATCH " << label << " volume " << x.Volume() << " -> " << y.Volume() << "\n";
                    ok = false;
                }
                out << "ok " << label << " (" << checked << " values, volume " << y.Volume() << ")\n";
            }
        }
    }
    if (qcfProjectSerializer::ToJson(project) != qcfProjectSerializer::ToJson(*loaded))
    {
        out << "MISMATCH JSON after reload\n";
        ok = false;
    }
    // Version 1 file: taper base as a radius, no overlap; opens with the
    // migration and the defaults.
    {
        const QByteArray v1 = R"({"format":"qcf","version":1,"name":"old","distanceBetweenStations":20,
            "stations":[{"name":"S1","transfer":"direct","sections":[{"type":"cylinder","name":"C",
            "parameters":{"diameter":10,"height":8,"topTaper":1,"topTaperAngle":30,"topBaseRadius":3}}]}]})";
        QString warning;
        auto old = qcfProjectSerializer::FromJson(v1, &error, &warning);
        bool good = old && warning.isEmpty() && old->Stations().size() == 1;
        if (good)
        {
            const auto& section = *old->Stations()[0]->Sections()[0];
            double base = -1, overlapValue = -1;
            for (const auto& parameter : section.Parameters())
            {
                if (parameter.key == "topBaseDiameter") base = parameter.value;
                if (parameter.key == "overlap") overlapValue = parameter.value;
            }
            good = std::abs(base - 6.0) < 1e-9 && overlapValue == 0.0 && section.UnknownParameters().empty();
            const QByteArray again = qcfProjectSerializer::ToJson(*old);
            good = good && again.contains(QByteArray("\"version\": ") + QByteArray::number(qcfProjectSerializer::Version)) && !again.contains("BaseRadius");
        }
        out << (good ? "ok version 1 file migrated\n" : "FAIL version 1 file\n");
        ok = ok && good;
    }

    // Newer file: opens with a warning, keeps an unknown value.
    {
        const QByteArray v9 = R"({"format":"qcf","version":9,"savedWith":"QCF 9","name":"new","distanceBetweenStations":20,
            "stations":[{"name":"S1","transfer":"direct","sections":[{"type":"cylinder","name":"C",
            "parameters":{"diameter":10,"height":8,"futureKnurl":2.5}}]}]})";
        QString warning;
        auto newer = qcfProjectSerializer::FromJson(v9, &error, &warning);
        bool good = newer && !warning.isEmpty();
        if (good)
        {
            const QByteArray again = qcfProjectSerializer::ToJson(*newer);
            good = again.contains("\"futureKnurl\": 2.5");
        }
        out << (good ? "ok newer file: warning, unknown value kept\n" : "FAIL newer file\n");
        ok = ok && good;
    }

    // STEP assembly: write, read back, check the structure.
    {
        project.Layout();
        const QString stepPath = reportFile + ".step";
        bool good = qcfStepExporter::Export(project, stepPath, &error);
        if (good)
        {
            STEPCAFControl_Reader reader;
            reader.SetNameMode(true);
            Handle(TDocStd_Document) document;
            XCAFApp_Application::GetApplication()->NewDocument("MDTV-XCAF", document);
            good = reader.ReadFile(stepPath.toLocal8Bit().constData()) == IFSelect_RetDone && reader.Transfer(document);
            if (good)
            {
                Handle(XCAFDoc_ShapeTool) shapes = XCAFDoc_DocumentTool::ShapeTool(document->Main());
                TDF_LabelSequence roots;
                shapes->GetFreeShapes(roots);
                good = roots.Length() == 1 && shapes->IsAssembly(roots.Value(1));
                if (good)
                {
                    TDF_LabelSequence stations;
                    shapes->GetComponents(roots.Value(1), stations);
                    out << "STEP parts:";
                    good = stations.Length() == static_cast<int>(project.Stations().size());
                    for (int i = 1; good && i <= stations.Length(); ++i)
                    {
                        TDF_Label part;
                        shapes->GetReferredShape(stations.Value(i), part);
                        // A plain part, not a sub-assembly.
                        good = shapes->IsSimpleShape(part);
                        Handle(TDataStd_Name) name;
                        if (part.FindAttribute(TDataStd_Name::GetID(), name))
                            out << " [" << QString::fromStdWString(std::wstring(name->Get().ToWideString())) << "]";
                    }
                    out << "\n";
                }
            }
        }
        out << (good ? QString("ok STEP assembly\n") : "FAIL STEP assembly " + error + "\n");
        ok = ok && good;
    }

    out << (ok ? "RESULT PASS\n" : "RESULT FAIL\n");
    return ok;
}
