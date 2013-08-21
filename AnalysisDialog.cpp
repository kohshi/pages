#include "AnalysisDialog.h"

#include <qwt_plot_layout.h>
#include <qwt_legend.h>
#include <qwt_legend_item.h>
#include <qwt_plot_grid.h>
#include <qwt_column_symbol.h>
#include <qwt_series_data.h>
#include <qwt_plot.h>

#include <QSlider>
#include <QCloseEvent>
#include <QFileInfo>
#include <QPushButton>

class Histogram: public QwtPlotHistogram
{
public:
    Histogram( const QString &, const QColor & );

    void setColor(const QColor &color);
    template <class _T> void setValues(int numValues, const _T *values);
};

AnalysisDialog::AnalysisDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.setupUi(this);

    mpPlot =      new QwtPlot(this);
    mpPlot->setAutoReplot(true);
    mpHistogram = new Histogram("", Qt::black);

    mpApplyButton = ui.buttonBox->button(QDialogButtonBox::Apply);

    ui.sliderHigh->setRange(0, 255);
    ui.sliderLow->setRange(0, 255);
    ui.sliderHigh->setSliderPosition(255);
    ui.sliderLow->setSliderPosition(0);
    ui.spinBoxHigh->setValue(ui.sliderHigh->value());
    ui.spinBoxLow->setValue(ui.sliderLow->value());

    ui.centralLayout->insertWidget(0, mpPlot);

    connect(ui.sliderHigh, SIGNAL(sliderMoved(int)), this, SLOT(changeSpinBoxHigh(int)));
    connect(ui.sliderLow,  SIGNAL(sliderMoved(int)), this, SLOT(changeSpinBoxLow(int)));
    connect(ui.sliderHigh, SIGNAL(sliderReleased()), this, SLOT(changeLevelHigh()));
    connect(ui.sliderLow,  SIGNAL(sliderReleased()), this, SLOT(changeLevelLow()));
    connect(ui.spinBoxHigh, SIGNAL(editingFinished()), this, SLOT(changeSliderPositionHigh()));
    connect(ui.spinBoxLow,  SIGNAL(editingFinished()), this, SLOT(changeSliderPositionLow()));
    connect(ui.applyThisCheckBox, SIGNAL(stateChanged(int)), this, SLOT(changeFromToComboBox(int)));
    connect(ui.fromComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(changeToComboBox(int)));
    connect(ui.toComboBox,   SIGNAL(currentIndexChanged(int)), this, SLOT(changeFromComboBox(int)));
    connect(ui.rotateSpinBox, SIGNAL(valueChanged(double)), this, SLOT(changeRotate()));

    connect(mpApplyButton, SIGNAL(released()), this, SLOT(apply()));

    setWindowFlags(Qt::WindowStaysOnTopHint | windowFlags());
}

AnalysisDialog::~AnalysisDialog()
{
    if(mpHistogram) delete mpHistogram;
}

void AnalysisDialog::open(const QImage &image, const QList<Page> &pages){
    ui.fromComboBox->clear();
    ui.toComboBox->clear();
    ui.applyThisCheckBox->setChecked(false);
    ui.filterPage->setEnabled(ui.applyThisCheckBox->isChecked());
    ui.filterPage->setCurrentIndex(0);

    for(int i = 0; i < pages.size(); i++){
        QFileInfo file(pages[i].fileName());
        ui.fromComboBox->addItem(file.fileName());
        ui.toComboBox->addItem(file.fileName());
    }
    ui.fromComboBox->setCurrentIndex(0);
    ui.toComboBox->setCurrentIndex(pages.size()-1);
    ui.fromComboBox->setEnabled(ui.applyThisCheckBox->isChecked());
    ui.toComboBox->setEnabled(ui.applyThisCheckBox->isChecked());
    mpApplyButton->setEnabled(false);
}

void AnalysisDialog::analyze(const QImage &image){
    int samples[256] = {};

    for(int j = 0; j < image.height(); j++){
        for(int i = 0; i < image.width(); i++){
            QRgb rgb = image.pixel(i, j);
            int y = qBound(0, (int)(0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb) + 0.5), 255);
            samples[y]++;
        }
    }
    mpHistogram->setValues<int>(256, samples);
    mpHistogram->attach(mpPlot);
    mpPlot->replot();
}

void AnalysisDialog::changeSpinBoxHigh(int value){
    ui.spinBoxHigh->setValue(value);
    if(ui.spinBoxLow->value() >= value){
        ui.sliderLow->setSliderPosition(value);
        ui.spinBoxLow->setValue(value);
    }
    mpApplyButton->setEnabled(true);
}
void AnalysisDialog::changeSpinBoxLow(int value){
    ui.spinBoxLow->setValue(value);
    if(ui.spinBoxHigh->value() <= value){
        ui.sliderHigh->setSliderPosition(value);
        ui.spinBoxHigh->setValue(value);
    }
    mpApplyButton->setEnabled(true);
}


void AnalysisDialog::changeSliderPositionHigh(){
    int value = ui.spinBoxHigh->value();
    ui.sliderHigh->setSliderPosition(value);
    if(ui.spinBoxLow->value() >= value){
        ui.sliderLow->setSliderPosition(value);
        ui.spinBoxLow->setValue(value);
    }
    mpApplyButton->setEnabled(true);
}

void AnalysisDialog::changeSliderPositionLow(){
    int value = ui.spinBoxLow->value();
    ui.sliderLow->setSliderPosition(value);
    if(ui.spinBoxHigh->value() <= value){
        ui.sliderHigh->setSliderPosition(value);
        ui.spinBoxHigh->setValue(value);
    }
    mpApplyButton->setEnabled(true);
}

int AnalysisDialog::levelLow()const{
    return ui.sliderLow->value();
}
int AnalysisDialog::levelHigh()const{
    return ui.sliderHigh->value();
}
double AnalysisDialog::rotate()const{
    return ui.rotateSpinBox->value();
}

enum EvenOdd AnalysisDialog::filterPage()const{
    enum EvenOdd filterPages[] = { All, Even, Odd };
    return filterPages[ui.filterPage->currentIndex()];
}

void AnalysisDialog::changeLevelHigh(){
    changeSpinBoxHigh(ui.sliderHigh->value());
    mpApplyButton->setEnabled(true);
    emit changed();
}
void AnalysisDialog::changeLevelLow(){
    changeSpinBoxLow(ui.sliderLow->value());
    mpApplyButton->setEnabled(true);
    emit changed();
}
void AnalysisDialog::changeRotate(){
    mpApplyButton->setEnabled(true);
    emit changed();
}

void AnalysisDialog::changeFromToComboBox(int state){
    ui.filterPage->setEnabled(ui.applyThisCheckBox->isChecked());
    ui.fromComboBox->setEnabled(ui.applyThisCheckBox->isChecked());
    ui.toComboBox->setEnabled(ui.applyThisCheckBox->isChecked());
    mpApplyButton->setEnabled(true);
}

void AnalysisDialog::closeEvent(QCloseEvent *event){
    emit closed();
    event->accept();
}

QString AnalysisDialog::fromFileName()const{
    return ui.fromComboBox->currentText();
}
QString AnalysisDialog::toFileName()const{
    return ui.toComboBox->currentText();
}

bool AnalysisDialog::applyThisOtherFiles()const{
    return ui.applyThisCheckBox->isChecked();
}

void AnalysisDialog::changeFromComboBox(int toIndex){
    int fromIndex = ui.fromComboBox->currentIndex();
    if(fromIndex > toIndex){
        ui.fromComboBox->setCurrentIndex(toIndex);
    }
    mpApplyButton->setEnabled(true);
}

void AnalysisDialog::changeToComboBox(int fromIndex){
    int toIndex = ui.toComboBox->currentIndex();
    if(fromIndex > toIndex){
        ui.toComboBox->setCurrentIndex(fromIndex);
    }
    mpApplyButton->setEnabled(true);
}

void AnalysisDialog::apply(){
    mpApplyButton->setEnabled(false);
    emit applied();
}

void AnalysisDialog::setPage(const Page &page){
    setLevelHigh(page.levelHigh());
    setLevelLow(page.levelLow());
    setRotate(page.rotate());
    analyze(*page.image());
}

/////

Histogram::Histogram( const QString &title, const QColor &symbolColor ):
    QwtPlotHistogram( title )
{
    setStyle( QwtPlotHistogram::Columns );

    setColor( symbolColor );
}

void Histogram::setColor( const QColor &symbolColor )
{
    QColor color = symbolColor;
    color.setAlpha( 180 );

    setPen( QPen( Qt::black ) );
    setBrush( QBrush( color ) );

    QwtColumnSymbol *symbol = new QwtColumnSymbol( QwtColumnSymbol::Box );
    symbol->setFrameStyle( QwtColumnSymbol::Raised );
    symbol->setLineWidth( 2 );
    symbol->setPalette( QPalette( color ) );
    setSymbol( symbol );
}

template <class _T>
void Histogram::setValues(int numValues, const _T *values)
{
    QVector<QwtIntervalSample> samples( numValues );
    for ( int i = 0; i < numValues; i++ )
    {
        QwtInterval interval( double( i ), i + 1.0 );
        interval.setBorderFlags( QwtInterval::ExcludeMaximum );

        samples[i] = QwtIntervalSample( values[i], interval );
    }

    setData( new QwtIntervalSeriesData( samples ) );
}
