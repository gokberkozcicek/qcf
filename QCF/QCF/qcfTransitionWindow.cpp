#define _USE_MATH_DEFINES
#include "qcfTransitionWindow.h"

#include "qcfCustomRenderer.h"
#include "qcfProject.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QToolButton>
#include "qcfIcons.h"
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Standard_Failure.hxx>
#include <QSignalBlocker>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <QVTKOpenGLNativeWidget.h>

#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>

#include <vtkActor.h>
#include <vtkCallbackCommand.h>
#include <vtkRenderWindowInteractor.h>
#include <vtkCamera.h>
#include <vtkGenericOpenGLRenderWindow.h>
#include <vtkProperty.h>
#include <vtkRenderer.h>
#include <vtkTransform.h>

#include <algorithm>
#include <cmath>

namespace
{
    // Seconds per station passed and for the change of shape at the end.
    constexpr double HopSeconds = 1.4;
    constexpr double MorphSeconds = 1.0;
    constexpr int TickMs = 30;
}

qcfTransitionWindow::qcfTransitionWindow(std::shared_ptr<qcfProject> project, QWidget* parent)
    : QWidget(parent, Qt::Window), m_project(std::move(project))
{
    setAttribute(Qt::WA_DeleteOnClose);
    setWindowTitle("Transition Simulation");
    resize(900, 620);

    m_from = new QComboBox(this);
    m_to = new QComboBox(this);
    if (m_project)
    {
        // Name and step index, as in the Match Volume form.
        const auto& stations = m_project->Stations();
        for (size_t i = 0; i < stations.size(); ++i)
        {
            const QString name = QString("%1  (%2)").arg(QString::fromStdString(stations[i]->Name())).arg(i);
            m_from->addItem(name);
            m_to->addItem(name);
        }
    }
    if (m_to->count() > 1)
        m_to->setCurrentIndex(1);

    m_play = new QPushButton("Play", this);
    auto* replay = new QPushButton("Replay", this);
    m_slider = new QSlider(Qt::Horizontal, this);
    m_slider->setRange(0, 1000);
    m_status = new QLabel(this);

    m_back = new QPushButton(style()->standardIcon(QStyle::SP_ArrowBack), "Back", this);
    m_back->setToolTip("The previous transfer (one station back)");
    m_next = new QPushButton(style()->standardIcon(QStyle::SP_ArrowForward), "Next", this);
    m_next->setToolTip("The next transfer (one station on)");
    m_next->setLayoutDirection(Qt::RightToLeft);   // icon after the text
    connect(m_back, &QPushButton::clicked, this, [this]() { StepPair(-1); });
    connect(m_next, &QPushButton::clicked, this, [this]() { StepPair(1); });

    // Section view: the parts cut in half along their axis, as in the
    // main window.
    m_sectionView = new QToolButton(this);
    m_sectionView->setIcon(qcfIcons::SectionView());
    m_sectionView->setIconSize(QSize(20, 20));
    m_sectionView->setCheckable(true);
    m_sectionView->setAutoRaise(true);
    m_sectionView->setToolTip("Section View: show the parts cut in half");
    connect(m_sectionView, &QToolButton::toggled, this, [this]()
    {
        const double t = m_time;
        Rebuild();
        SetTime(t);
    });

    auto* controls = new QHBoxLayout;
    controls->addWidget(m_sectionView);
    controls->addSpacing(4);
    controls->addWidget(m_back);
    controls->addWidget(m_next);
    controls->addSpacing(8);
    controls->addWidget(new QLabel("From", this));
    controls->addWidget(m_from);
    controls->addSpacing(8);
    controls->addWidget(new QLabel("To", this));
    controls->addWidget(m_to);
    controls->addSpacing(12);
    controls->addWidget(m_play);
    controls->addWidget(replay);
    controls->addWidget(m_slider, 1);

    m_vtkWidget = new QVTKOpenGLNativeWidget(this);
    m_renderWindow = vtkSmartPointer<vtkGenericOpenGLRenderWindow>::New();
    m_vtkWidget->setRenderWindow(m_renderWindow);
    m_renderer = vtkSmartPointer<vtkRenderer>::New();
    m_renderer->GradientBackgroundOn();
    m_renderer->SetBackground(0.32, 0.34, 0.43);
    m_renderer->SetBackground2(0.82, 0.85, 0.90);
    m_renderWindow->AddRenderer(m_renderer);
    // No VTK key commands here either (3 turns on red-blue stereo, ...).
    if (vtkRenderWindowInteractor* interactor = m_renderWindow->GetInteractor())
    {
        auto swallowKeys = vtkSmartPointer<vtkCallbackCommand>::New();
        swallowKeys->SetCallback([](vtkObject*, unsigned long, void* clientData, void*)
        {
            static_cast<vtkCallbackCommand*>(clientData)->SetAbortFlag(1);
        });
        swallowKeys->SetClientData(swallowKeys.GetPointer());
        interactor->AddObserver(vtkCommand::CharEvent, swallowKeys, 1000.0f);
    }
    m_shapes = std::make_unique<qcfCustomRenderer>();
    m_shapes->SetVTKNativeRenderer(m_renderer);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(controls);
    layout->addWidget(m_vtkWidget, 1);
    layout->addWidget(m_status);

    m_timer = new QTimer(this);
    m_timer->setInterval(TickMs);
    connect(m_timer, &QTimer::timeout, this, [this]() { Step(); });

    connect(m_play, &QPushButton::clicked, this, [this]()
    {
        if (m_timer->isActive())
        {
            m_timer->stop();
            m_play->setText("Play");
            return;
        }
        if (m_time >= 1.0)
            SetTime(0.0);
        m_timer->start();
        m_play->setText("Pause");
    });
    connect(replay, &QPushButton::clicked, this, [this]()
    {
        SetTime(0.0);
        m_timer->start();
        m_play->setText("Pause");
    });
    connect(m_slider, &QSlider::sliderMoved, this, [this](int value)
    {
        m_timer->stop();
        m_play->setText("Play");
        SetTime(value / 1000.0);
    });
    auto changed = [this]()
    {
        m_timer->stop();
        m_play->setText("Play");
        UpdateStepButtons();
        Rebuild();
    };
    connect(m_from, &QComboBox::currentIndexChanged, this, changed);
    connect(m_to, &QComboBox::currentIndexChanged, this, changed);

    UpdateStepButtons();
    Rebuild();
}

void qcfTransitionWindow::StepPair(int delta)
{
    const int from = m_from->currentIndex() + delta;
    if (from < 0 || from + 1 >= m_to->count())
        return;
    // One change signal: From quietly, To with the rebuild.
    {
        const QSignalBlocker blocker(m_from);
        m_from->setCurrentIndex(from);
    }
    if (m_to->currentIndex() == from + 1)
    {
        UpdateStepButtons();
        m_timer->stop();
        m_play->setText("Play");
        Rebuild();
    }
    else
    {
        m_to->setCurrentIndex(from + 1);
    }
}

void qcfTransitionWindow::UpdateStepButtons()
{
    // Back: not before the first station; Next: not past the last.
    const int from = m_from->currentIndex();
    m_back->setEnabled(from > 0);
    m_next->setEnabled(from >= 0 && from + 2 < m_to->count());
}

qcfTransitionWindow::~qcfTransitionWindow() = default;

void qcfTransitionWindow::Rebuild()
{
    m_renderer->RemoveAllViewProps();
    m_moving.clear();
    m_target.clear();
    m_hops.clear();

    if (!m_project)
        return;
    const auto& stations = m_project->Stations();
    const int from = m_from->currentIndex();
    const int to = m_to->currentIndex();
    if (from < 0 || to < 0 || from >= static_cast<int>(stations.size()) || to >= static_cast<int>(stations.size()))
        return;

    const auto& start = stations[from];
    const auto& end = stations[to];
    m_distance = std::max(1.0, m_project->DistanceBetweenStations());

    // Centre of the moving part: it turns over about this point.
    Bnd_Box box;
    if (!start->Shape().IsNull())
        BRepBndLib::Add(start->Shape(), box);
    double xmin = 0, ymin = 0, zmin = 0, xmax = 0, ymax = 0, zmax = 0;
    if (!box.IsVoid())
        box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    m_centerX = start->Origin().X();
    m_centerZ = (zmin + zmax) / 2.0;

    // Hops from station to station; going back reverses each one.
    const int step = to >= from ? 1 : -1;
    for (int i = from; i != to; i += step)
    {
        const int next = i + step;
        // The transfer type belongs to the station the part leaves when
        // going forward, to the station it reaches when going back.
        const qcfTransferType transfer = stations[step > 0 ? i : next]->Transfer();
        m_hops.push_back({ stations[i]->Origin().X(), stations[next]->Origin().X(),
                           transfer == qcfTransferType::Rotate });
    }

    // Section view: the half towards the viewer (y < 0) removed. The part
    // turns about the Y axis, so the cut stays facing the viewer.
    auto shown = [this](const TopoDS_Shape& shape) -> TopoDS_Shape
    {
        if (!m_sectionView->isChecked() || shape.IsNull())
            return shape;
        Bnd_Box bounds;
        BRepBndLib::Add(shape, bounds);
        if (bounds.IsVoid())
            return shape;
        double x0, y0, z0, x1, y1, z1;
        bounds.Get(x0, y0, z0, x1, y1, z1);
        if (y0 >= 0.0)
            return shape;
        try
        {
            const TopoDS_Shape half = BRepPrimAPI_MakeBox(gp_Pnt(x0 - 1.0, y0 - 1.0, z0 - 1.0),
                                                          gp_Pnt(x1 + 1.0, 0.0, z1 + 1.0)).Shape();
            BRepAlgoAPI_Cut cut(shape, half);
            if (cut.IsDone() && !cut.HasErrors())
                return cut.Shape();
        }
        catch (const Standard_Failure&)
        {
        }
        return shape;
    };

    // Target: the "To" part, faint until the moving part arrives.
    if (!end->Shape().IsNull())
        m_target = m_shapes->AddTopoDS_Shape(shown(end->Shape()));
    if (!start->Shape().IsNull())
        m_moving = m_shapes->AddTopoDS_Shape(shown(start->Shape()));
    for (const auto& actor : m_moving)
        actor->GetProperty()->SetColor(0.95, 0.62, 0.30); // warm: the travelling part
    if (!m_moving.empty())
        m_moving.front()->GetProperty()->SetColor(0.95, 0.62, 0.30);
    if (m_moving.size() > 1)
        m_moving[1]->GetProperty()->SetColor(0.30, 0.15, 0.05);

    // Camera: front view over both stations.
    vtkCamera* camera = m_renderer->GetActiveCamera();
    camera->SetFocalPoint(0.0, 0.0, 0.0);
    camera->SetPosition(0.0, -1.0, 0.0);
    camera->SetViewUp(0.0, 0.0, 1.0);
    m_renderer->ResetCamera();
    camera->Zoom(0.85);

    int rotations = 0;
    for (const Hop& hop : m_hops)
        rotations += hop.rotate ? 1 : 0;
    m_status->setText(from == to
        ? QString("Same station: nothing to move.")
        : QString("%1 station(s) passed, %2 turn(s) over: the part arrives %3.")
              .arg(m_hops.size()).arg(rotations)
              .arg(rotations % 2 ? "upside down" : "the same way up"));

    SetTime(0.0);
}

void qcfTransitionWindow::SetTime(double t)
{
    m_time = std::clamp(t, 0.0, 1.0);
    m_slider->blockSignals(true);
    m_slider->setValue(static_cast<int>(m_time * 1000.0));
    m_slider->blockSignals(false);

    const double total = m_hops.size() * HopSeconds + MorphSeconds;
    const double seconds = m_time * total;
    const double travel = m_hops.size() * HopSeconds;

    // Where the part is: x, lift above its path and the angle turned.
    double x = m_centerX, lift = 0.0, angle = 0.0;
    double done = 0.0;
    for (const Hop& hop : m_hops)
    {
        const double s = std::clamp((seconds - done) / HopSeconds, 0.0, 1.0);
        // Smooth start and stop.
        const double e = s * s * (3.0 - 2.0 * s);
        if (s > 0.0)
        {
            x = hop.x0 + (hop.x1 - hop.x0) * e;
            if (hop.rotate)
            {
                lift = std::abs(hop.x1 - hop.x0) * 0.35 * std::sin(M_PI * e);
                angle += 180.0 * e;
            }
            else
            {
                lift = 0.0;
            }
        }
        done += HopSeconds;
    }

    auto transform = vtkSmartPointer<vtkTransform>::New();
    transform->PostMultiply();
    transform->Translate(-m_centerX, 0.0, -m_centerZ);
    transform->RotateY(angle);
    transform->Translate(x, 0.0, m_centerZ + lift);
    for (const auto& actor : m_moving)
        actor->SetUserTransform(transform);

    // End: the moving part fades out and the "To" part in.
    const double morph = std::clamp((seconds - travel) / MorphSeconds, 0.0, 1.0);
    for (const auto& actor : m_moving)
    {
        actor->GetProperty()->SetOpacity(1.0 - morph);
        actor->SetVisibility(morph < 1.0);
    }
    for (const auto& actor : m_target)
        actor->GetProperty()->SetOpacity(0.18 + 0.82 * morph);

    m_renderWindow->Render();
}

void qcfTransitionWindow::Step()
{
    const double total = m_hops.size() * HopSeconds + MorphSeconds;
    SetTime(m_time + TickMs / 1000.0 / total);
    if (m_time >= 1.0)
    {
        m_timer->stop();
        m_play->setText("Play");
    }
}
