#include "InspectorDialog.h"
#include "ui_InspectorDialog.h"
#include "Page.h"

#include <QCloseEvent>
#include <QStandardItemModel>

InspectorDialog::InspectorDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::InspectorDialogClass)
{
    ui->setupUi(this);

    mpModel = new QStandardItemModel(this);
    ui->informationTable->setModel(mpModel);
    //ui->informationTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    //ui->informationTable->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    QPalette palette = ui->informationTable->palette();
    palette.setColor(QPalette::Base, Qt::transparent);
    ui->informationTable->setPalette(palette);

    setWindowFlags(Qt::WindowStaysOnTopHint | windowFlags());
}

InspectorDialog::~InspectorDialog()
{
    delete ui;
}

void InspectorDialog::setMainPage(const Page &page){
    mpModel->clear();

    mpModel->setItem(0, 0, new QStandardItem(QString("FileName: ")));
    mpModel->setItem(0, 1, new QStandardItem(page.fileName()));
    mpModel->setItem(1, 0, new QStandardItem(QString("Resolution: ")));
    mpModel->setItem(1, 1, new QStandardItem(QString::number(page.image()->width()) + " x " + QString::number(page.image()->height())));
    mpModel->setItem(2, 0, new QStandardItem(QString("LevelHigh: ")));
    mpModel->setItem(2, 1, new QStandardItem(QString::number(page.levelHigh())));
    mpModel->setItem(3, 0, new QStandardItem(QString("LevelLow: ")));
    mpModel->setItem(3, 1, new QStandardItem(QString::number(page.levelLow())));
}

void InspectorDialog::closeEvent(QCloseEvent *event){
    emit closed();
    event->accept();
}

