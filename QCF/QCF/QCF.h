#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_QCF.h"

class QCF : public QMainWindow
{
    Q_OBJECT

public:
    QCF(QWidget *parent = nullptr);
    ~QCF();

private:
    Ui::QCFClass ui;
};

