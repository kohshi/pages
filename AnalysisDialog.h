#ifndef ANALYSISDIALOG_H
#define ANALYSISDIALOG_H

#include <QDialog>

#include <qwt_plot_histogram.h>

#include "ui_AnalysisDialog.h"

class Histogram;
class QwtPlot;

class AnalysisDialog : public QDialog
{
    Q_OBJECT
    
public:
    explicit AnalysisDialog(QWidget *parent = 0);
    ~AnalysisDialog();

    void analyze(const QImage &image);
    int levelLow()const;
    int levelHigh()const;

    void setLevelHigh(int value);
    void setLevelLow(int value);

signals:
    void levelChanged();
    void closed();

protected:
    virtual void closeEvent(QCloseEvent *);

private slots:
    void sliderHighMoved(int value);
    void sliderLowMoved(int value);
    void sliderReleased();

private:
    Ui::AnalysisDialogClass ui;

    QwtPlot   *mpPlot;
    Histogram *mpHistogram;
};

inline void AnalysisDialog::setLevelHigh(int value){
    ui.sliderHigh->setSliderPosition(value);
    ui.sliderHighLineEdit->setText(QString::number(value));
}
inline void AnalysisDialog::setLevelLow(int value){
    ui.sliderLow->setSliderPosition(value);
    ui.sliderLowLineEdit->setText(QString::number(value));
}

#endif // ANALYSISDIALOG_H
