#include "InspectorDialog.h"
#include "ui_InspectorDialog.h"

#include <QCloseEvent>

InspectorDialog::InspectorDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::InspectorDialog)
{
    ui->setupUi(this);
}

InspectorDialog::~InspectorDialog()
{
    delete ui;
}

void InspectorDialog::closeEvent(QCloseEvent *event){
    emit closed();
    event->accept();
}

