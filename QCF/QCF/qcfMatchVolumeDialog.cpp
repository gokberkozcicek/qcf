#include "qcfMatchVolumeDialog.h"
#include "qcfProjectWindow.h"
#include "qcfProject.h"
#include "qcfStation.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

namespace
{
    QString Swatch(const std::array<double, 3>& c)
    {
        return QString("<span style='color:rgb(%1,%2,%3)'>&#9632;</span>")
            .arg(int(c[0] * 255)).arg(int(c[1] * 255)).arg(int(c[2] * 255));
    }

    QString Volume(double v)
    {
        return QString::number(v, 'f', 3) + QString::fromUtf8(" mm\xC2\xB3");
    }
}

qcfMatchVolumeDialog::qcfMatchVolumeDialog(qcfProjectWindow* window, const qcfStation* master, const qcfStation* slave)
    : QDialog(window), m_window(window)
{
    setWindowTitle("Match Volume");
    setModal(true);

    m_master = new QComboBox(this);
    m_slave = new QComboBox(this);
    const auto& stations = window->Project()->Stations();
    for (size_t i = 0; i < stations.size(); ++i)
    {
        const QString name = QString("%1  (%2)").arg(QString::fromStdString(stations[i]->Name())).arg(i);
        m_master->addItem(name);
        m_slave->addItem(name);
        if (stations[i].get() == master)
            m_master->setCurrentIndex(static_cast<int>(i));
        if (stations[i].get() == slave)
            m_slave->setCurrentIndex(static_cast<int>(i));
    }

    m_masterVolume = new QLabel(this);
    m_slaveVolume = new QLabel(this);
    m_difference = new QLabel(this);
    m_status = new QLabel(this);
    m_status->setWordWrap(true);

    auto* masterLabel = new QLabel(Swatch(MasterColor()) + " Master", this);
    auto* slaveLabel = new QLabel(Swatch(SlaveColor()) + " Slave", this);

    auto* form = new QFormLayout;
    form->addRow(masterLabel, m_master);
    form->addRow("Master volume", m_masterVolume);
    form->addRow(slaveLabel, m_slave);
    form->addRow("Slave volume", m_slaveVolume);
    form->addRow("Difference", m_difference);

    auto* note = new QLabel("The height of the slave's top work piece section is changed "
                            "so its volume equals the master's.", this);
    note->setWordWrap(true);

    auto* buttons = new QDialogButtonBox(this);
    m_apply = buttons->addButton("Match", QDialogButtonBox::AcceptRole);
    buttons->addButton(QDialogButtonBox::Close);
    m_apply->setDefault(true);
    // Match keeps the form open: another pair can follow.
    disconnect(buttons, &QDialogButtonBox::accepted, nullptr, nullptr);
    connect(m_apply, &QPushButton::clicked, this, &qcfMatchVolumeDialog::Apply);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(note);
    layout->addWidget(m_status);
    layout->addWidget(buttons);
    setMinimumWidth(360);

    connect(m_master, &QComboBox::currentIndexChanged, this, [this]() { m_status->clear(); Update(); });
    connect(m_slave, &QComboBox::currentIndexChanged, this, [this]() { m_status->clear(); Update(); });
    Update();
}

qcfStation* qcfMatchVolumeDialog::Station(const QComboBox* combo) const
{
    const auto& stations = m_window->Project()->Stations();
    const int index = combo->currentIndex();
    return index >= 0 && index < static_cast<int>(stations.size()) ? stations[index].get() : nullptr;
}

void qcfMatchVolumeDialog::Update()
{
    const qcfStation* master = Station(m_master);
    const qcfStation* slave = Station(m_slave);
    m_masterVolume->setText(master ? Volume(master->Volume()) : QString());
    m_slaveVolume->setText(slave ? Volume(slave->Volume()) : QString());
    if (master && slave && master->Volume() > 0.0)
    {
        const double d = slave->Volume() - master->Volume();
        m_difference->setText(QString("%1%2  (%3%4 %)").arg(d >= 0 ? "+" : "").arg(Volume(d))
            .arg(d >= 0 ? "+" : "").arg(100.0 * d / master->Volume(), 0, 'f', 2));
    }
    else
    {
        m_difference->clear();
    }

    QString problem;
    if (!master || !slave)
        problem = "Choose two stations.";
    else if (master == slave)
        problem = "Master and slave must be different stations.";
    else if (!qcfProject::CanMatchVolume(slave))
        problem = "The slave has no work piece section with a height.";
    else if (master->Volume() <= 0.0)
        problem = "The master has no volume.";
    m_apply->setEnabled(problem.isEmpty());
    if (!problem.isEmpty())
        m_status->setText(problem);

    m_window->ShowMatchHighlight(master, slave);
}

void qcfMatchVolumeDialog::Apply()
{
    qcfStation* master = Station(m_master);
    qcfStation* slave = Station(m_slave);
    const bool ok = m_window->ApplyMatchVolume(slave, master);
    Update();
    m_status->setText(ok ? "Matched." : "The volume could not be matched.");
}
