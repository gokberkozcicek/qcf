#include "qcfVolumeCharts.h"

#include "qcfProject.h"

#include <QVBoxLayout>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>

#include <algorithm>
#include <cmath>

namespace
{
    // Light theme in the viewer's blue-grey colours.
    QChart* NewChart(const QString& title)
    {
        auto* chart = new QChart();
        chart->setTheme(QChart::ChartThemeLight);
        chart->setTitle(title);
        QFont font = chart->titleFont();
        font.setBold(true);
        font.setPointSizeF(font.pointSizeF() + 1.0);
        chart->setTitleFont(font);
        chart->setTitleBrush(QColor(26, 34, 48));
        chart->setBackgroundBrush(QColor(246, 248, 251));
        chart->setPlotAreaBackgroundBrush(QColor(255, 255, 255));
        chart->setPlotAreaBackgroundVisible(true);
        chart->setBackgroundRoundness(0);
        chart->setMargins(QMargins(4, 4, 4, 4));
        chart->legend()->hide();
        chart->setAnimationOptions(QChart::NoAnimation);
        return chart;
    }

    void Style(QAbstractAxis* axis)
    {
        axis->setLabelsColor(QColor(50, 60, 75));
        axis->setGridLineColor(QColor(222, 227, 234));
        axis->setLinePenColor(QColor(150, 160, 175));
    }

    // Value axis from min to max with room for the bar labels.
    QValueAxis* ValueAxis(double minimum, double maximum, const QString& title)
    {
        auto* axis = new QValueAxis();
        const double span = std::max(maximum - minimum, std::max(std::abs(maximum), 1.0) * 0.1);
        axis->setRange(minimum < 0.0 ? minimum - span * 0.15 : 0.0, maximum > 0.0 ? maximum + span * 0.15 : 0.0);
        axis->setTitleText(title);
        axis->setLabelFormat("%.0f");
        axis->applyNiceNumbers();
        Style(axis);
        return axis;
    }
}

qcfVolumeCharts::qcfVolumeCharts(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(2, 2, 2, 2);
    layout->setSpacing(4);

    m_volumeView = new QChartView(NewChart("Station volumes"), this);
    m_differenceView = new QChartView(NewChart("Difference from station 1"), this);
    for (QChartView* view : { m_volumeView, m_differenceView })
    {
        view->setRenderHint(QPainter::Antialiasing);
        view->setMinimumHeight(180);
        layout->addWidget(view, 1);
    }
    setMinimumWidth(260);
}

void qcfVolumeCharts::Update(const qcfProject* project)
{
    // New charts each time: replacing series and axes in place leaves
    // stale axes behind in Qt Charts.
    QChart* volumes = NewChart("Station volumes (mm³)");
    QChart* differences = NewChart("Difference from station 1 (mm³)");

    QStringList names;
    auto* volumeSet = new QBarSet("Volume");
    auto* differenceSet = new QBarSet("Difference");
    volumeSet->setColor(QColor(95, 130, 175));
    volumeSet->setBorderColor(QColor(50, 75, 110));
    differenceSet->setColor(QColor(205, 120, 60));
    differenceSet->setBorderColor(QColor(140, 75, 30));

    double maxVolume = 0.0, minDifference = 0.0, maxDifference = 0.0;
    if (project)
    {
        const auto& stations = project->Stations();
        const double first = stations.empty() ? 0.0 : stations.front()->Volume();
        for (size_t i = 0; i < stations.size(); ++i)
        {
            const double volume = stations[i]->Volume();
            const double difference = volume - first;
            names << QString::number(i + 1);
            *volumeSet << volume;
            *differenceSet << difference;
            maxVolume = std::max(maxVolume, volume);
            minDifference = std::min(minDifference, difference);
            maxDifference = std::max(maxDifference, difference);
        }
    }

    auto addBars = [&](QChart* chart, QBarSet* set, QValueAxis* valueAxis, const QString& format)
    {
        auto* series = new QBarSeries();
        series->append(set);
        series->setBarWidth(0.6);
        series->setLabelsVisible(true);
        series->setLabelsFormat(format);
        series->setLabelsPrecision(6);
        series->setLabelsPosition(QAbstractBarSeries::LabelsOutsideEnd);
        set->setLabelColor(QColor(26, 34, 48));
        chart->addSeries(series);

        auto* categories = new QBarCategoryAxis();
        categories->append(names);
        categories->setTitleText("Station");
        Style(categories);
        chart->addAxis(categories, Qt::AlignBottom);
        chart->addAxis(valueAxis, Qt::AlignLeft);
        series->attachAxis(categories);
        series->attachAxis(valueAxis);
    };
    addBars(volumes, volumeSet, ValueAxis(0.0, maxVolume, QString()), "@value");
    addBars(differences, differenceSet, ValueAxis(minDifference, maxDifference, QString()), "@value");

    QChart* oldVolumes = m_volumeView->chart();
    QChart* oldDifferences = m_differenceView->chart();
    m_volumeView->setChart(volumes);
    m_differenceView->setChart(differences);
    delete oldVolumes;
    delete oldDifferences;
}
