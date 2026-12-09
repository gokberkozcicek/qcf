#pragma once

#include <QDialog>
#include <array>

class qcfProjectWindow;
class qcfStation;
class QComboBox;
class QLabel;
class QPushButton;

// Match Volume form: the slave station gets the volume of the master
// station (the height of its top work piece section changes). While it is
// open, the master and the slave are highlighted in their colours.
class qcfMatchVolumeDialog : public QDialog
{
public:
    qcfMatchVolumeDialog(qcfProjectWindow* window, const qcfStation* master, const qcfStation* slave);

    static std::array<double, 3> MasterColor() { return { 0.15, 0.45, 1.0 }; }
    static std::array<double, 3> SlaveColor() { return { 0.1, 0.8, 0.3 }; }

private:
    qcfStation* Station(const QComboBox* combo) const;
    void Update();   // labels, button and highlight for the chosen stations
    void Apply();

    qcfProjectWindow* m_window = nullptr;
    QComboBox* m_master = nullptr;
    QComboBox* m_slave = nullptr;
    QLabel* m_masterVolume = nullptr;
    QLabel* m_slaveVolume = nullptr;
    QLabel* m_difference = nullptr;
    QLabel* m_status = nullptr;
    QPushButton* m_apply = nullptr;
};
