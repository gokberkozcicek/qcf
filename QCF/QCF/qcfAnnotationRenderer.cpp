#include "qcfAnnotationRenderer.h"

#include <vtkBillboardTextActor3D.h>
#include <vtkTextProperty.h>

#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>

#include <vtkActor.h>
#include <vtkCellArray.h>
#include <vtkConeSource.h>
#include <vtkPoints.h>
#include <vtkPolyData.h>
#include <vtkPolyDataMapper.h>
#include <vtkProperty.h>
#include <vtkTubeFilter.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include <string>
#include <cstdio>

qcfAnnotationRenderer::qcfAnnotationRenderer()
{
}

qcfAnnotationRenderer::~qcfAnnotationRenderer()
{
}

void qcfAnnotationRenderer::DrawStationNumbers(
    const qcfProject* project)
{
    if (!project || !m_renderer)
        return;

    // ---------------------------------------------------------
    // Find global bounding box
    // ---------------------------------------------------------
    double globalZMax = -std::numeric_limits<double>::max();

    for (const auto& station : project->Stations())
    {
        if (!station)
            continue;

        TopoDS_Shape shape =
            station->Shape();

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
    for (const auto& station : project->Stations())
    {
        if (!station)
            continue;

        TopoDS_Shape shape =
            station->Shape();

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
            std::to_string(project->StationNumber(station.get()));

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
            0.08,
            0.10,
            0.14);

        property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();

        // ---------------------------------------------
        // Add to renderer
        // ---------------------------------------------
        textActor->PickableOff();
        m_renderer->AddActor(
            textActor);

        if (ShowVolumes)
        {
            // Same anchor as the number, moved down on screen so it stays
            // under the number from every view direction.
            char volumeText[64];
            std::snprintf(volumeText, sizeof(volumeText), "V = %.1f mm³", station->Volume());

            auto volumeActor = vtkSmartPointer<vtkBillboardTextActor3D>::New();
            volumeActor->SetInput(volumeText);
            volumeActor->SetPosition(centerX, centerY, labelZ);
            volumeActor->SetDisplayOffset(0, -(StationFontSize / 2 + VolumeFontSize));
            vtkTextProperty* volumeProperty = volumeActor->GetTextProperty();
            volumeProperty->SetFontSize(VolumeFontSize);
            volumeProperty->SetColor(0.08, 0.10, 0.14);
            volumeProperty->SetJustificationToCentered();
            volumeProperty->SetVerticalJustificationToCentered();
            volumeActor->PickableOff();
            m_renderer->AddActor(volumeActor);
        }
    }
}


namespace
{
    struct Point { double x, y, z; };

    // Highest Z of all stations, or false when nothing is drawn.
    bool TopOfStations(const qcfProject* project, double& zmax)
    {
        zmax = -std::numeric_limits<double>::max();
        for (const auto& station : project->Stations())
        {
            if (!station || station->Shape().IsNull())
                continue;
            Bnd_Box box;
            BRepBndLib::Add(station->Shape(), box);
            if (box.IsVoid())
                continue;
            double x0, y0, z0, x1, y1, z1;
            box.Get(x0, y0, z0, x1, y1, z1);
            zmax = std::max(zmax, z1);
        }
        return zmax > -std::numeric_limits<double>::max();
    }

    vtkSmartPointer<vtkActor> MakeArrow(const std::vector<Point>& path, double size)
    {
        auto points = vtkSmartPointer<vtkPoints>::New();
        auto lines = vtkSmartPointer<vtkCellArray>::New();
        const double headLength = size * 2.5;

        // The shaft stops where the head starts.
        std::vector<Point> shaft = path;
        const Point end = path.back();
        Point before = path[path.size() - 2];
        double dx = end.x - before.x, dy = end.y - before.y, dz = end.z - before.z;
        const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
        dx /= length; dy /= length; dz /= length;
        shaft.back() = { end.x - dx * headLength, end.y - dy * headLength, end.z - dz * headLength };

        lines->InsertNextCell(static_cast<vtkIdType>(shaft.size()));
        for (const Point& p : shaft)
            lines->InsertCellPoint(points->InsertNextPoint(p.x, p.y, p.z));

        auto polyData = vtkSmartPointer<vtkPolyData>::New();
        polyData->SetPoints(points);
        polyData->SetLines(lines);

        auto tube = vtkSmartPointer<vtkTubeFilter>::New();
        tube->SetInputData(polyData);
        tube->SetRadius(size * 0.35);
        tube->SetNumberOfSides(16);
        tube->CappingOn();

        auto shaftMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        shaftMapper->SetInputConnection(tube->GetOutputPort());
        auto shaftActor = vtkSmartPointer<vtkActor>::New();
        shaftActor->SetMapper(shaftMapper);
        return shaftActor;
    }

    vtkSmartPointer<vtkActor> MakeHead(const std::vector<Point>& path, double size)
    {
        const Point end = path.back();
        const Point before = path[path.size() - 2];
        double dx = end.x - before.x, dy = end.y - before.y, dz = end.z - before.z;
        const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
        dx /= length; dy /= length; dz /= length;
        const double headLength = size * 2.5;

        auto cone = vtkSmartPointer<vtkConeSource>::New();
        cone->SetHeight(headLength);
        cone->SetRadius(size);
        cone->SetResolution(24);
        cone->SetDirection(dx, dy, dz);
        // The cone source is centred on its axis: put the tip on the end.
        cone->SetCenter(end.x - dx * headLength * 0.5, end.y - dy * headLength * 0.5, end.z - dz * headLength * 0.5);

        auto mapper = vtkSmartPointer<vtkPolyDataMapper>::New();
        mapper->SetInputConnection(cone->GetOutputPort());
        auto actor = vtkSmartPointer<vtkActor>::New();
        actor->SetMapper(mapper);
        return actor;
    }
}

void qcfAnnotationRenderer::DrawTransferArrows(const qcfProject* project)
{
    if (!project || !m_renderer)
        return;

    const auto& stations = project->Stations();
    double zmax = 0.0;
    if (stations.size() < 2 || !TopOfStations(project, zmax))
        return;

    const double distance = project->DistanceBetweenStations();
    if (distance <= 0.0)
        return;

    // Same height as the station numbers, between them.
    const double z = zmax + 10.0;
    const double size = distance * 0.03;

    for (size_t i = 0; i + 1 < stations.size(); ++i)
    {
        const double x0 = stations[i]->Origin().X() + distance * 0.22;
        const double x1 = stations[i + 1]->Origin().X() - distance * 0.22;
        const double y = stations[i]->Origin().Y();

        std::vector<Point> path;
        if (stations[i]->Transfer() == qcfTransferType::Rotate)
        {
            // Half ellipse over the gap: the part is turned over.
            const double cx = (x0 + x1) * 0.5;
            const double rx = (x1 - x0) * 0.5;
            const double rz = rx * 0.8;
            const int segments = 32;
            for (int k = 0; k <= segments; ++k)
            {
                const double pi = 3.14159265358979323846;
                const double a = pi - pi * k / segments;
                path.push_back({ cx + rx * std::cos(a), y, z + rz * std::sin(a) });
            }
        }
        else
        {
            path.push_back({ x0, y, z });
            path.push_back({ x1, y, z });
        }

        for (vtkSmartPointer<vtkActor> actor : { MakeArrow(path, size), MakeHead(path, size) })
        {
            actor->GetProperty()->SetColor(0.15, 0.25, 0.55);
            actor->PickableOff();
            m_renderer->AddActor(actor);
        }
    }
}
