#ifndef ANALYSISDIALOG_H
#define ANALYSISDIALOG_H

#include <QDialog>
#include <QList>
#include <QString>

#include "Page.h"

#include "ui_AnalysisDialog.h"

enum EvenOdd{
    All,
    Even,
    Odd
};

class QCPBars;
class QCPItemTracer;
class QCPItemText;

class AnalysisDialog : public QDialog
{
    Q_OBJECT
    
public:
    explicit AnalysisDialog(QWidget *parent = 0);
    ~AnalysisDialog();

    void open(const QImage &image, const QList<Page> &pages);
    int levelLow()const;
    int levelHigh()const;
    double rotate()const;
    enum EvenOdd filterPage()const;

    void setPage(const Page &page);

    bool    applyThisOtherFiles()const;
    QString fromFileName()const;
    QString toFileName()const;

signals:
    void changed();
    void closed();
    void applied();

protected:
    virtual void closeEvent(QCloseEvent *);

private slots:
    void changeSpinBoxHigh(int value);
    void changeSpinBoxLow(int value);
    void changeSliderPositionHigh();
    void changeSliderPositionLow();
    void changeLevelHigh();
    void changeLevelLow();
    void changeRotate();

    void changeFromToComboBox(int state);
    void changeFromComboBox(int toIndex);
    void changeToComboBox(int fromIndex);

    void apply();

    void histogramMouseMoved(QMouseEvent *event);
    void toggleVisibility(QCPLegend* legend,QCPAbstractLegendItem* item,QMouseEvent* event);

private:
    void analyze(const QImage &image, bool axisAutoScale = true);

    void setLevelHigh(int value);
    void setLevelLow(int value);
    void setRotate(double rotate);

private:
    Ui::AnalysisDialogClass ui;
    QPushButton *mpApplyButton;
    const Page *mpCurrentPage;

    enum ColorHistogram{
        R,
        G,
        B,
        Y,
        numColorHistogram,
    };
    static const QString CHART_NAMES[];
    static const Qt::GlobalColor CHART_COLORS[];

    QCPBars *mpHistogramBars[numColorHistogram];
    QCPItemTracer *mpMouseTracer;
    QCPItemText *mpMouseText;
};

inline void AnalysisDialog::setLevelHigh(int value){
    ui.sliderHigh->setSliderPosition(value);
    ui.spinBoxHigh->setValue(value);
}
inline void AnalysisDialog::setLevelLow(int value){
    ui.sliderLow->setSliderPosition(value);
    ui.spinBoxLow->setValue(value);
}
inline void AnalysisDialog::setRotate(double rotate){
    ui.rotateSpinBox->setValue(rotate);
}

#endif // ANALYSISDIALOG_H
