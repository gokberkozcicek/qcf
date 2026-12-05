#include "qcfAnnotationRenderer.h"

#include <vtkBillboardTextActor3D.h>
#include <vtkTextProperty.h>

#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>

#include <algorithm>
#include <string>

qcfAnnotationRenderer::qcfAnnotationRenderer()
{
}

qcfAnnotationRenderer::~qcfAnnotationRenderer()
{
}

void qcfAnnotationRenderer::DrawStationNumbers(
    qcfProjectViewModel* project)
{
    if (!project || !m_renderer)
        return;

    // ---------------------------------------------------------
    // Find global bounding box
    // ---------------------------------------------------------
    double globalZMax = -std::numeric_limits<double>::max();

    for (const auto& station : project->GetStations())
    {
        if (!station)
            continue;

        TopoDS_Shape shape =
            station->GetUnionShape();

        if (shape.IsNull())
            continue;

        Bnd_Box bbox;

        BRepBndLib::Add(
            shape,
            bbox);

        // Bnd_Box::Get() throws on an empty box (e.g. no work piece sections)
        if (bbox.IsVoid())
            continue;

        Standard_Real xmin, ymin, zmin;
        Standard_Real xmax, ymax, zmax;

        bbox.Get(
            xmin,
            ymin,
            zmin,
            xmax,
            ymax,
            zmax);

        globalZMax =
            std::max(globalZMax,
                static_cast<double>(zmax));
    }

    if (globalZMax ==
        -std::numeric_limits<double>::max())
    {
        return;
    }

    // ---------------------------------------------------------
    // Common label offset
    // ---------------------------------------------------------
    const double offset = 10.0;

    const double labelZ =
        globalZMax + offset;

    // ---------------------------------------------------------
    // Create station labels
    // ---------------------------------------------------------
    for (const auto& station : project->GetStations())
    {
        if (!station)
            continue;

        TopoDS_Shape shape =
            station->GetUnionShape();

        if (shape.IsNull())
            continue;

        // ---------------------------------------------
        // Station bounding box
        // ---------------------------------------------
        Bnd_Box bbox;

        BRepBndLib::Add(
            shape,
            bbox);

        // Bnd_Box::Get() throws on an empty box (e.g. no work piece sections)
        if (bbox.IsVoid())
            continue;

        Standard_Real xmin, ymin, zmin;
        Standard_Real xmax, ymax, zmax;

        bbox.Get(
            xmin,
            ymin,
            zmin,
            xmax,
            ymax,
            zmax);

        // ---------------------------------------------
        // Station center
        // ---------------------------------------------
        const double centerX =
            (xmin + xmax) * 0.5;

        const double centerY =
            (ymin + ymax) * 0.5;

        // ---------------------------------------------
        // Create text actor
        // ---------------------------------------------
        auto textActor =
            vtkSmartPointer<
            vtkBillboardTextActor3D>::New();

        const std::string text =
            std::to_string(station->StationId());

        textActor->SetInput(
            text.c_str());

        textActor->SetPosition(
            centerX,
            centerY,
            labelZ);

        // ---------------------------------------------
        // Text properties
        // ---------------------------------------------
        vtkTextProperty* property =
            textActor->GetTextProperty();

        property->SetFontSize(StationFontSize);
        property->SetBold(true);

        property->SetColor(
            1.0,
            1.0,
            1.0);

        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();

        // ---------------------------------------------
        // Add to renderer
        // ---------------------------------------------
        m_renderer->AddActor(
            textActor);
    }
}
