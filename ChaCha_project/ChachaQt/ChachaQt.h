#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_ChachaQt.h"

class ChachaQt : public QMainWindow
{
    Q_OBJECT

public:
    ChachaQt(QWidget *parent = nullptr);
    ~ChachaQt();

private:
    Ui::ChachaQtClass ui;
};

