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

    void setPages(const QList<Page> &pages);
    int levelLow()const;
    int levelHigh()const;
    double rotate()const;
    bool isCropRectEnabled()const;
    QRect cropRect()const;
    enum EvenOdd filterPage()const;
    bool    applyToOtherFiles()const;
    int fromIndex()const;
    int toIndex()const;

    void setMainPage(const Page &page);
    void setCropRect(QRect cropRect);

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
    void changeCrop();

    void changeFromToComboBox(bool checked);
    void changeFromComboBox(int toIndex);
    void changeToComboBox(int fromIndex);

    void apply();

    void histogramMouseMoved(QMouseEvent *event);
    void yAxisRangeChanged(const QCPRange &newRange);

private:
    void analyze(const QImage &image, bool axisAutoScale = true);

    void setLevelHigh(int value);
    void setLevelLow(int value);
    void setRotate(double rotate);

private:
    Ui::AnalysisDialogClass ui;
    QPushButton *mpApplyButton;
    const Page *mpCurrentPage;

    QCPBars *mpHistogramBars;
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
    ui.rotate->setChecked(rotate != 0.0);
    ui.rotateSpinBox->setValue(rotate);
}
inline bool AnalysisDialog::isCropRectEnabled()const{
    return ui.crop->isChecked();
}

#endif // ANALYSISDIALOG_H
