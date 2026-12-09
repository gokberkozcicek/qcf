#define _USE_MATH_DEFINES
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

#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <HLRAlgo_Projector.hxx>
#include <HLRBRep_Algo.hxx>
#include <HLRBRep_HLRToShape.hxx>
#include <Standard_Failure.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>
#include <gp_Ax2.hxx>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include <map>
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


namespace
{
    // One polyline in the drawing plane (u to the right, v up).
    using Polyline = std::vector<std::pair<double, double>>;

    // Edges of the shape seen from +Z, in the X-Y frame of the station axis
    // (u = X - axisX, v = Y - axisY): the visible ones, or with hidden the
    // ones covered by material above them.
    std::vector<Polyline> TopViewLines(const TopoDS_Shape& shape, double axisX, double axisY,
                                       double deflection, bool hidden)
    {
        std::vector<Polyline> lines;
        try
        {
            Handle(HLRBRep_Algo) algo = new HLRBRep_Algo();
            algo->Add(shape);
            const gp_Ax2 frame(gp_Pnt(axisX, axisY, 0.0), gp_Dir(0.0, 0.0, 1.0), gp_Dir(1.0, 0.0, 0.0));
            algo->Projector(HLRAlgo_Projector(frame));
            algo->Update();
            algo->Hide();

            HLRBRep_HLRToShape toShape(algo);
            const TopoDS_Shape sharp = hidden ? toShape.HCompound() : toShape.VCompound();
            const TopoDS_Shape outline = hidden ? toShape.OutLineHCompound() : toShape.OutLineVCompound();
            for (const TopoDS_Shape& part : { sharp, outline })
            {
                if (part.IsNull())
                    continue;
                for (TopExp_Explorer it(part, TopAbs_EDGE); it.More(); it.Next())
                {
                    BRepAdaptor_Curve curve(TopoDS::Edge(it.Current()));
                    GCPnts_QuasiUniformDeflection points(curve, deflection);
                    if (!points.IsDone() || points.NbPoints() < 2)
                        continue;
                    Polyline line;
                    for (int i = 1; i <= points.NbPoints(); ++i)
                    {
                        const gp_Pnt p = points.Value(i);
                        line.emplace_back(p.X(), p.Y());
                    }
                    lines.push_back(line);
                }
            }
        }
        catch (const Standard_Failure&)
        {
        }
        return lines;
    }

    // Collects lines and filled triangles of one drawing, then makes the
    // actors. Drawing plane: world X = x0 + u, Z = z0 + v, at Y = y.
    struct Drawing
    {
        double x0 = 0.0, y = 0.0, z0 = 0.0;
        vtkSmartPointer<vtkPoints> linePoints = vtkSmartPointer<vtkPoints>::New();
        vtkSmartPointer<vtkCellArray> lines = vtkSmartPointer<vtkCellArray>::New();
        vtkSmartPointer<vtkPoints> fillPoints = vtkSmartPointer<vtkPoints>::New();
        vtkSmartPointer<vtkCellArray> fills = vtkSmartPointer<vtkCellArray>::New();

        void Line(const Polyline& polyline)
        {
            lines->InsertNextCell(static_cast<vtkIdType>(polyline.size()));
            for (const auto& p : polyline)
                lines->InsertCellPoint(linePoints->InsertNextPoint(x0 + p.first, y, z0 + p.second));
        }
        // The polyline as dashes: dash drawn, gap left out, repeated along
        // its length (VTK has no line stipple).
        void DashedLine(const Polyline& polyline, double dash, double gap)
        {
            const double period = dash + gap;
            double phase = 0.0; // position within the current period
            Polyline current;
            for (size_t i = 0; i + 1 < polyline.size(); ++i)
            {
                double u = polyline[i].first, v = polyline[i].second;
                const double du = polyline[i + 1].first - u, dv = polyline[i + 1].second - v;
                double remaining = std::sqrt(du * du + dv * dv);
                if (remaining <= 0.0)
                    continue;
                const double eu = du / remaining, ev = dv / remaining;
                while (remaining > 0.0)
                {
                    const bool inDash = phase < dash;
                    const double step = std::min(remaining, (inDash ? dash : period) - phase);
                    if (inDash)
                    {
                        if (current.empty())
                            current.emplace_back(u, v);
                        current.emplace_back(u + eu * step, v + ev * step);
                    }
                    u += eu * step; v += ev * step;
                    remaining -= step;
                    phase += step;
                    if (inDash && phase >= dash)
                    {
                        Line(current);
                        current.clear();
                    }
                    if (phase >= period)
                        phase = 0.0;
                }
            }
            if (current.size() > 1)
                Line(current);
        }
        void Segment(double u0, double v0, double u1, double v1)
        {
            Line({ { u0, v0 }, { u1, v1 } });
        }
        // Arrowhead with its tip at (u, v), pointing along (du, dv).
        void Arrow(double u, double v, double du, double dv, double size)
        {
            const double length = std::sqrt(du * du + dv * dv);
            du /= length; dv /= length;
            const double bu = u - du * size, bv = v - dv * size;
            const double w = size * 0.2;
            fills->InsertNextCell(3);
            fills->InsertCellPoint(fillPoints->InsertNextPoint(x0 + u, y, z0 + v));
            fills->InsertCellPoint(fillPoints->InsertNextPoint(x0 + bu - dv * w, y, z0 + bv + du * w));
            fills->InsertCellPoint(fillPoints->InsertNextPoint(x0 + bu + dv * w, y, z0 + bv - du * w));
        }
        void AddTo(vtkRenderer* renderer, const double color[3]) const
        {
            auto linesData = vtkSmartPointer<vtkPolyData>::New();
            linesData->SetPoints(linePoints);
            linesData->SetLines(lines);
            auto lineMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            lineMapper->SetInputData(linesData);
            auto lineActor = vtkSmartPointer<vtkActor>::New();
            lineActor->SetMapper(lineMapper);
            lineActor->GetProperty()->SetColor(color[0], color[1], color[2]);
            lineActor->GetProperty()->SetLineWidth(1.2f);
            lineActor->GetProperty()->LightingOff();
            lineActor->PickableOff();
            renderer->AddActor(lineActor);

            auto fillData = vtkSmartPointer<vtkPolyData>::New();
            fillData->SetPoints(fillPoints);
            fillData->SetPolys(fills);
            auto fillMapper = vtkSmartPointer<vtkPolyDataMapper>::New();
            fillMapper->SetInputData(fillData);
            auto fillActor = vtkSmartPointer<vtkActor>::New();
            fillActor->SetMapper(fillMapper);
            fillActor->GetProperty()->SetColor(color[0], color[1], color[2]);
            fillActor->GetProperty()->LightingOff();
            fillActor->PickableOff();
            renderer->AddActor(fillActor);
        }
    };

    void AddText(vtkRenderer* renderer, const std::string& text, double x, double y, double z,
                 int fontSize, const double color[3], bool alignLeft, double orientation = 0.0)
    {
        auto actor = vtkSmartPointer<vtkBillboardTextActor3D>::New();
        actor->SetInput(text.c_str());
        actor->SetPosition(x, y, z);
        vtkTextProperty* property = actor->GetTextProperty();
        property->SetFontFamilyToArial();
        property->SetFontSize(fontSize);
        property->SetColor(color[0], color[1], color[2]);
        // A soft light box behind the value keeps it readable over lines.
        property->SetBackgroundColor(1.0, 1.0, 1.0);
        property->SetBackgroundOpacity(0.7);
        property->SetOrientation(orientation);
        if (alignLeft)
            property->SetJustificationToLeft();
        else
            property->SetJustificationToCentered();
        property->SetVerticalJustificationToCentered();
        actor->PickableOff();
        renderer->AddActor(actor);
    }

    std::string Format(double value)
    {
        char text[32];
        std::snprintf(text, sizeof(text), "%.2f", value);
        return text;
    }
}

void qcfAnnotationRenderer::DrawTopViews(const qcfProject* project)
{
    if (!project || !m_renderer)
        return;

    double zmax = 0.0;
    if (!TopOfStations(project, zmax))
        return;

    // Largest radius of any station: every drawing sits on the same line.
    double rmax = 0.0;
    for (const auto& station : project->Stations())
        for (const auto& section : station->Sections(qcfSectionRole::WorkPiece))
            rmax = std::max(rmax, std::max(section->StartDiameter(), section->EndDiameter()) / 2.0);
    if (rmax <= 0.0)
        return;

    // Above the station numbers and the transfer arcs.
    const double distance = project->DistanceBetweenStations();
    const double centerZ = zmax + 10.0 + 0.3 * distance + 1.6 * rmax;
    const double arrow = std::max(0.4, rmax * 0.12);
    const double gap = std::max(1.0, rmax * 0.35);
    const double lineColor[3] = { 0.08, 0.10, 0.14 };
    const double dimensionColor[3] = { 0.0, 0.40, 0.78 };

    for (const auto& station : project->Stations())
    {
        const TopoDS_Shape& shape = station->Shape();
        if (shape.IsNull())
            continue;
        const double axisX = station->Origin().X();
        const double axisY = station->Origin().Y();

        // Outline.
        Drawing outline;
        outline.x0 = axisX;
        outline.y = axisY;
        outline.z0 = centerZ;
        // Hidden line removal is slow: reuse the lines of an unchanged shape.
        TopViewCache& cached = m_topViewCache[station.get()];
        if (!cached.shape.IsSame(shape) || cached.deflection != rmax * 0.005)
        {
            cached.shape = shape;
            cached.deflection = rmax * 0.005;
            cached.visible = TopViewLines(shape, axisX, axisY, cached.deflection, false);
            cached.hidden = TopViewLines(shape, axisX, axisY, cached.deflection, true);
        }
        for (const Polyline& line : cached.visible)
            outline.Line(line);
        // Edges under material: dashed.
        const double dash = std::max(0.3, rmax * 0.08);
        for (const Polyline& line : cached.hidden)
            outline.DashedLine(line, dash, dash * 0.6);
        // Centre mark.
        const double c = arrow * 0.6;
        outline.Segment(-c, 0.0, c, 0.0);
        outline.Segment(0.0, -c, 0.0, c);
        outline.AddTo(m_renderer, lineColor);

        Drawing dims = outline;
        dims.linePoints = vtkSmartPointer<vtkPoints>::New();
        dims.lines = vtkSmartPointer<vtkCellArray>::New();
        dims.fillPoints = vtkSmartPointer<vtkPoints>::New();
        dims.fills = vtkSmartPointer<vtkCellArray>::New();

        if (!ShowDimensions)
            continue;

        // What the top view shows of every section (work piece and the
        // punch / die cavities): circles get a diameter above the drawing,
        // straight edges (flats, sides) an aligned dimension beside it.
        struct Linear
        {
            double angle;       // measuring direction n in the plan, degrees
            double a, b;        // the two edges, along n
            double pa, pb;      // where each edge's extension line starts, across n
            std::string label;
        };
        std::vector<std::pair<double, std::string>> diameters;
        std::vector<Linear> linears;
        double planRadius = 0.0;
        auto parameter = [](const qcfSection& section, const char* key, double fallback)
        {
            for (const qcfSectionParameter& p : section.Parameters())
                if (p.key == key)
                    return p.value;
            return fallback;
        };
        auto addDiameter = [&diameters](double d, const std::string& prefix)
        {
            if (d <= 1e-6)
                return;
            for (const auto& existing : diameters)
                if (std::abs(existing.first - d) < 1e-6)
                    return;
            diameters.emplace_back(d, prefix + Format(d));
        };
        auto addLinear = [&linears](const Linear& line)
        {
            for (const Linear& existing : linears)
            {
                const double turn = std::remainder(existing.angle - line.angle, 180.0);
                if (std::abs(turn) < 1e-3 && std::abs((existing.b - existing.a) - (line.b - line.a)) < 1e-6)
                    return;
            }
            linears.push_back(line);
        };
        for (qcfSectionRole role : { qcfSectionRole::WorkPiece, qcfSectionRole::Punch, qcfSectionRole::Die })
        {
            for (const auto& section : station->Sections(role))
            {
                planRadius = std::max(planRadius, section->PlanRadius());
                const std::string type = section->TypeKey();
                const double rotation = parameter(*section, "rotation", 0.0);
                // The punch is built upside down: its local x is -X.
                const bool flipped = section->Geometry()->Direction().Z() < 0.0;
                if (type == "hexagon")
                {
                    const double sw = parameter(*section, "sw", section->StartDiameter());
                    const double flatEnd = sw / (2.0 * std::sqrt(3.0));
                    addLinear({ 90.0 + rotation, -sw / 2.0, sw / 2.0, flatEnd, flatEnd, "SW " + Format(sw) });
                }
                else if (type == "rectangle")
                {
                    const double w = parameter(*section, "width", 0.0);
                    const double d = parameter(*section, "depth", 0.0);
                    addLinear({ rotation, -w / 2.0, w / 2.0, d / 2.0, d / 2.0, "W " + Format(w) });
                    addLinear({ 90.0 + rotation, -d / 2.0, d / 2.0, w / 2.0, w / 2.0, "D " + Format(d) });
                }
                else if (type == "dCylinder")
                {
                    const double d = parameter(*section, "diameter", section->StartDiameter());
                    const double w = parameter(*section, "width", d);
                    const double r = d / 2.0, flat = w - r;
                    const double half = std::sqrt(std::max(0.0, r * r - flat * flat));
                    addDiameter(d, "\xC3\x98");
                    addLinear({ (flipped ? 180.0 : 0.0) + rotation, -r, flat, 0.0, half, "W " + Format(w) });
                }
                else if (type == "torx")
                {
                    addDiameter(parameter(*section, "outerDiameter", 0.0), "A ");
                    addDiameter(parameter(*section, "innerDiameter", 0.0), "B ");
                }
                else
                {
                    addDiameter(section->StartDiameter(), "\xC3\x98");
                    addDiameter(section->EndDiameter(), "\xC3\x98");
                }
            }
        }

        // Diameters above the drawing, smallest nearest, one level each:
        // extension lines up from the circle, arrows outwards, value above.
        std::sort(diameters.begin(), diameters.end());
        const double level = std::max(gap, rmax * 0.45);
        for (size_t k = 0; k < diameters.size(); ++k)
        {
            const double r = diameters[k].first / 2.0;
            const double v = planRadius + level * (k + 1);
            dims.Segment(-r, 0.0, -r, v + arrow * 0.5);
            dims.Segment(r, 0.0, r, v + arrow * 0.5);
            dims.Segment(-r, v, r, v);
            dims.Arrow(-r, v, -1.0, 0.0, arrow);
            dims.Arrow(r, v, 1.0, 0.0, arrow);
            AddText(m_renderer, diameters[k].second, axisX, axisY, centerZ + v + arrow * 1.2, 13, dimensionColor, false);
        }

        // Straight edges: a dimension line parallel to the measured
        // direction, outside the drawing on the right (or below), one level
        // per dimension on the same side, the value along the line.
        std::map<int, int> sideLevels;
        for (const Linear& line : linears)
        {
            const double rad = line.angle * M_PI / 180.0;
            const double nu = std::cos(rad), nv = std::sin(rad);
            // Across n, towards the right, else downwards.
            double pu = -nv, pv = nu;
            if (pu < -1e-6 || (std::abs(pu) <= 1e-6 && pv > 0.0))
            {
                pu = -pu;
                pv = -pv;
            }
            const int side = static_cast<int>(std::lround(std::atan2(pv, pu) * 180.0 / M_PI / 30.0));
            const int k = sideLevels[side]++;
            const double s = planRadius + level * (k + 1);
            auto at = [&](double n, double q, double& u, double& v)
            {
                u = n * nu + q * pu;
                v = n * nv + q * pv;
            };
            double u0, v0, u1, v1;
            // Extension lines from the edges out to the dimension line.
            at(line.a, line.pa, u0, v0);
            at(line.a, s + arrow * 0.5, u1, v1);
            dims.Segment(u0, v0, u1, v1);
            at(line.b, line.pb, u0, v0);
            at(line.b, s + arrow * 0.5, u1, v1);
            dims.Segment(u0, v0, u1, v1);
            // The dimension line and its arrows.
            at(line.a, s, u0, v0);
            at(line.b, s, u1, v1);
            dims.Segment(u0, v0, u1, v1);
            dims.Arrow(u0, v0, -nu, -nv, arrow);
            dims.Arrow(u1, v1, nu, nv, arrow);
            // Value along the line, readable (never upside down).
            double angle = std::remainder(line.angle, 180.0);
            if (angle <= -90.0 + 1e-9)
                angle += 180.0;
            double tu, tv;
            at((line.a + line.b) / 2.0, s + arrow * 1.2, tu, tv);
            AddText(m_renderer, line.label, axisX + tu, axisY, centerZ + tv, 13, dimensionColor, false, angle);
        }
        if (ShowDimensions)
            dims.AddTo(m_renderer, dimensionColor);
    }
}

void qcfAnnotationRenderer::DrawSideDimensions(const qcfProject* project)
{
    if (!project || !m_renderer || !ShowDimensions)
        return;

    // Largest part radius: sizes of arrows and gaps follow it.
    double rmax = 0.0;
    for (const auto& station : project->Stations())
        for (const auto& section : station->Sections(qcfSectionRole::WorkPiece))
            rmax = std::max(rmax, std::max(section->StartDiameter(), section->EndDiameter()) / 2.0);
    if (rmax <= 0.0)
        return;
    const double arrow = std::max(0.4, rmax * 0.12);
    const double gap = std::max(1.0, rmax * 0.45);
    const double color[3] = { 0.0, 0.40, 0.78 };

    for (const auto& station : project->Stations())
    {
        const auto& sections = station->Sections(qcfSectionRole::WorkPiece);
        if (sections.empty())
            continue;
        const double axisX = station->Origin().X();
        // Just in front of the cut face (the camera looks along +Y).
        const double y = station->Origin().Y() - rmax * 0.02;

        Drawing dims;
        dims.x0 = axisX;
        dims.y = y;
        dims.z0 = 0.0;

        // Half width of each section in the cut (hexagon: across corners).
        auto halfWidth = [](const qcfSection& section) { return section.SideHalfWidth(); };
        double stationHalf = 0.0;
        for (const auto& section : sections)
            stationHalf = std::max(stationHalf, halfWidth(*section));

        // Heights: a chain on the left, the total further out.
        const double chainU = -stationHalf - gap;
        const double totalU = chainU - gap * 1.4;
        const double zStart = sections.front()->Position().Z();
        double zEnd = zStart;
        for (const auto& section : sections)
        {
            const double z0 = section->Position().Z();
            const double z1 = z0 + section->Height();
            zEnd = std::max(zEnd, z1);
            const double h = halfWidth(*section);
            // Extension lines from the section's corners.
            dims.Segment(-h, z0, chainU - arrow * 0.5, z0);
            dims.Segment(-h, z1, chainU - arrow * 0.5, z1);
            dims.Segment(chainU, z0, chainU, z1);
            if (z1 - z0 > arrow * 2.2)
            {
                dims.Arrow(chainU, z1, 0.0, 1.0, arrow);
                dims.Arrow(chainU, z0, 0.0, -1.0, arrow);
            }
            AddText(m_renderer, Format(z1 - z0), axisX + chainU - arrow * 0.6, y, (z0 + z1) / 2.0, 12, color, false);
        }
        if (sections.size() > 1)
        {
            dims.Segment(chainU - arrow * 0.5, zStart, totalU - arrow * 0.5, zStart);
            dims.Segment(chainU - arrow * 0.5, zEnd, totalU - arrow * 0.5, zEnd);
            dims.Segment(totalU, zStart, totalU, zEnd);
            dims.Arrow(totalU, zEnd, 0.0, 1.0, arrow);
            dims.Arrow(totalU, zStart, 0.0, -1.0, arrow);
            AddText(m_renderer, Format(zEnd - zStart), axisX + totalU - arrow * 0.6, y, (zStart + zEnd) / 2.0, 12, color, false);
        }

        // Diameters: across each section at its middle, value on the right.
        for (const auto& section : sections)
        {
            const double z = section->Position().Z() + section->Height() / 2.0;
            const double h = halfWidth(*section);
            dims.Segment(-h, z, h, z);
            dims.Arrow(-h, z, -1.0, 0.0, arrow);
            dims.Arrow(h, z, 1.0, 0.0, arrow);
            dims.Segment(h, z, stationHalf + gap * 0.4, z);
            std::string label;
            if (section->TypeKey() == "hexagon")
                label = "SW" + Format(section->StartDiameter());
            else if (!section->DimensionLabel().empty())
                label = section->DimensionLabel();
            else if (std::abs(section->StartDiameter() - section->EndDiameter()) > 1e-6)
                label = "\xC3\x98" + Format(section->StartDiameter()) + "/" + Format(section->EndDiameter());
            else
                label = "\xC3\x98" + Format(section->StartDiameter());
            AddText(m_renderer, label, axisX + stationHalf + gap * 0.5, y, z, 12, color, true);
        }
        dims.AddTo(m_renderer, color);
    }
}
