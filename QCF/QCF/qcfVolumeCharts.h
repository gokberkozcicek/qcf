#pragma once

#include <QWidget>

class qcfProject;
class QChart;
class QChartView;

// Two bar charts: the volume of each station, and each station's volume
// difference from station 0.
class qcfVolumeCharts : public QWidget
{
public:
    explicit qcfVolumeCharts(QWidget* parent = nullptr);

    // Draws the charts again from the project's station volumes.
    void Update(const qcfProject* project);

private:
    QChartView* m_volumeView = nullptr;
    QChartView* m_differenceView = nullptr;
};
