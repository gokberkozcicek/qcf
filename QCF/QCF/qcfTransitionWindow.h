#pragma once

#include <QWidget>

#include <vtkSmartPointer.h>

#include <memory>
#include <vector>

class qcfProject;
class qcfCustomRenderer;
class QComboBox;
class QPushButton;
class QToolButton;
class QSlider;
class QLabel;
class QTimer;
class QVTKOpenGLNativeWidget;
class vtkActor;
class vtkGenericOpenGLRenderWindow;
class vtkRenderer;

// Transition simulation: the part of the "From" station travels to the
// "To" station, station by station, straight for a direct transfer and
// turned over on an arc for a rotated one, then turns into the part of
// the "To" station.
class qcfTransitionWindow : public QWidget
{
public:
    explicit qcfTransitionWindow(std::shared_ptr<qcfProject> project, QWidget* parent = nullptr);
    ~qcfTransitionWindow() override;

private:
    void Rebuild();          // actors for the chosen stations, back to the start
    void SetTime(double t);  // 0..1 over the whole animation
    void Step();

    std::shared_ptr<qcfProject> m_project;

    QComboBox* m_from = nullptr;
    QComboBox* m_to = nullptr;
    QPushButton* m_play = nullptr;
    // One transfer back / on: From and To become the previous / next pair
    // of neighbouring stations.
    QToolButton* m_sectionView = nullptr;   // parts cut in half (y < 0 removed)
    QPushButton* m_back = nullptr;
    QPushButton* m_next = nullptr;
    void StepPair(int delta);
    void UpdateStepButtons();
    QSlider* m_slider = nullptr;
    QLabel* m_status = nullptr;
    QTimer* m_timer = nullptr;
    QVTKOpenGLNativeWidget* m_vtkWidget = nullptr;
    vtkSmartPointer<vtkGenericOpenGLRenderWindow> m_renderWindow;
    vtkSmartPointer<vtkRenderer> m_renderer;
    std::unique_ptr<qcfCustomRenderer> m_shapes;

    // Moving part (faces and edges) and the target part.
    std::vector<vtkSmartPointer<vtkActor>> m_moving;
    std::vector<vtkSmartPointer<vtkActor>> m_target;

    // One hop per station passed: from x to the next station's x, turned
    // over or not.
    struct Hop { double x0, x1; bool rotate; };
    std::vector<Hop> m_hops;
    double m_centerX = 0.0, m_centerZ = 0.0, m_distance = 1.0;
    double m_time = 0.0;
};
