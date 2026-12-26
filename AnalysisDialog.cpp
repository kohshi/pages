#include "AnalysisDialog.h"

#include <external/qcustomplot/qcustomplot.h>

#include <QSlider>
#include <QCloseEvent>
#include <QFileInfo>
#include <QPushButton>
#include <QMouseEvent>

AnalysisDialog::AnalysisDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.setupUi(this);

    mpHistogramBars = new QCPBars(ui.histogram->xAxis, ui.histogram->yAxis);
    mpHistogramBars->setPen(QPen(Qt::gray));
    mpHistogramBars->setBrush(QBrush(Qt::gray));
    //ui.histogram->registerPlottable(mpHistogramBars);
    ui.histogram->setInteraction(QCP::iRangeDrag, true);
    ui.histogram->setInteraction(QCP::iRangeZoom, true);
    ui.histogram->axisRect()->setRangeDrag(Qt::Vertical);
    ui.histogram->axisRect()->setRangeZoom(Qt::Vertical);

    mpMouseTracer = new QCPItemTracer(ui.histogram);
    //ui.histogram->registerItem(mpMouseTracer);
    //mpMouseTracer->setBars(mpHistogramBars);
    mpMouseTracer->setGraphKey(0.0);
    mpMouseTracer->setStyle(QCPItemTracer::tsCircle);
    mpMouseTracer->setPen(QPen(Qt::red));
    mpMouseTracer->setBrush(Qt::red);
    mpMouseTracer->setSize(7);

    mpMouseText = new QCPItemText(ui.histogram);
    //ui.histogram->registerItem(mpMouseText);
    mpMouseText->position->setType(QCPItemPosition::ptAxisRectRatio);
    mpMouseText->setFont(QFont(font().family(), 12));
    mpMouseText->setPositionAlignment(Qt::AlignLeft);
    mpMouseText->position->setCoords(QPointF(0, 0));
    mpMouseText->setText("(-, -)");

    mpCurrentPage = 0;

    mpApplyButton = ui.buttonBox->button(QDialogButtonBox::Apply);

    ui.sliderHigh->setRange(0, 255);
    ui.sliderLow->setRange(0, 255);
    ui.sliderHigh->setSliderPosition(255);
    ui.sliderLow->setSliderPosition(0);
    ui.spinBoxHigh->setValue(ui.sliderHigh->value());
    ui.spinBoxLow->setValue(ui.sliderLow->value());
    ui.rotate->setChecked(false);
    ui.rotateSpinBox->setValue(0.);
    ui.crop->setChecked(false);
    ui.cropX->setValue(0);
    ui.cropY->setValue(0);
    ui.cropWidth->setValue(0);
    ui.cropHeight->setValue(0);
    ui.applyToOtherFiles->setChecked(false);

    connect(ui.sliderHigh, SIGNAL(sliderMoved(int)), this, SLOT(changeSpinBoxHigh(int)));
    connect(ui.sliderLow,  SIGNAL(sliderMoved(int)), this, SLOT(changeSpinBoxLow(int)));
    connect(ui.sliderHigh, SIGNAL(valueChanged(int)), this, SLOT(changeLevelHigh()));
    connect(ui.sliderLow,  SIGNAL(valueChanged(int)), this, SLOT(changeLevelLow()));
    connect(ui.spinBoxHigh, SIGNAL(editingFinished()), this, SLOT(changeSliderPositionHigh()));
    connect(ui.spinBoxLow,  SIGNAL(editingFinished()), this, SLOT(changeSliderPositionLow()));
    connect(ui.applyToOtherFiles, SIGNAL(clicked(bool)), this, SLOT(changeFromToComboBox(bool)));
    connect(ui.crop, SIGNAL(clicked()), this, SLOT(changeCrop()));
    connect(ui.cropX, SIGNAL(editingFinished()), this, SLOT(changeCrop()));
    connect(ui.cropY, SIGNAL(editingFinished()), this, SLOT(changeCrop()));
    connect(ui.cropWidth, SIGNAL(editingFinished()), this, SLOT(changeCrop()));
    connect(ui.cropHeight, SIGNAL(editingFinished()), this, SLOT(changeCrop()));
    connect(ui.fromComboBox, SIGNAL(currentIndexChanged(int)), this, SLOT(changeToComboBox(int)));
    connect(ui.toComboBox,   SIGNAL(currentIndexChanged(int)), this, SLOT(changeFromComboBox(int)));
    connect(ui.rotate, SIGNAL(clicked()), this, SLOT(changeRotate()));
    connect(ui.rotateSpinBox, SIGNAL(editingFinished()), this, SLOT(changeRotate()));
    connect(ui.histogram, SIGNAL(mouseMove(QMouseEvent*)), this, SLOT(histogramMouseMoved(QMouseEvent*)));
    connect(ui.histogram->yAxis, SIGNAL(rangeChanged(const QCPRange &)), this, SLOT(yAxisRangeChanged(const QCPRange &)));

    connect(mpApplyButton, SIGNAL(released()), this, SLOT(apply()));

    setWindowFlags(Qt::WindowStaysOnTopHint | windowFlags());
}

AnalysisDialog::~AnalysisDialog()
{
}

void AnalysisDialog::setPages(const QList<Page> &pages){
    ui.fromComboBox->clear();
    ui.toComboBox->clear();
    ui.applyToOtherFiles->setChecked(false);
    ui.filterPage->setCurrentIndex(0);

    for(int i = 0; i < pages.size(); i++){
        QFileInfo file(pages[i].fileName());
        ui.fromComboBox->addItem(file.fileName());
        ui.toComboBox->addItem(file.fileName());
    }
    ui.fromComboBox->setCurrentIndex(0);
    ui.toComboBox->setCurrentIndex(pages.size()-1);
    mpApplyButton->setEnabled(false);
}

void AnalysisDialog::analyze(const QImage &image, bool axisAutoScale){
    QVector<double> keys(256);
    QVector<double> samples(256);
    for(int i = 0; i < keys.size(); i++){
        keys[i] = i;
        samples[i] = 0;
    }
    for(int j = 0; j < image.height(); j++){
        for(int i = 0; i < image.width(); i++){
            QRgb rgb = image.pixel(i, j);
            int y = qBound(0, (int)(0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb) + 0.5), 255);
            samples[y] += 1.0;
        }
    }
    mpHistogramBars->setData(keys, samples);
    if(axisAutoScale){
        int numPixels = image.width()*image.height();
        ui.histogram->rescaleAxes();
        if(ui.histogram->yAxis->range().upper > numPixels*0.1){
            ui.histogram->yAxis->setRangeUpper(numPixels*0.1);
        }
    }
    ui.histogram->replot();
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
    return (ui.rotate->isChecked()) ? (ui.rotateSpinBox->value()) : (0.);
}
QRect AnalysisDialog::cropRect()const{
    return (ui.crop->isChecked()) ? (QRect(ui.cropX->value(), ui.cropY->value(), ui.cropWidth->value(), ui.cropHeight->value())) : (QRect());
}

enum EvenOdd AnalysisDialog::filterPage()const{
    enum EvenOdd filterPages[] = { All, Even, Odd };
    return filterPages[ui.filterPage->currentIndex()];
}

void AnalysisDialog::changeLevelHigh(){
    changeSpinBoxHigh(ui.sliderHigh->value());
    mpApplyButton->setEnabled(true);
    emit changed();
    bool autoAxisScale = false;
    if(mpCurrentPage == 0){
        return;
    }
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate(), QRect()), autoAxisScale);
}
void AnalysisDialog::changeLevelLow(){
    changeSpinBoxLow(ui.sliderLow->value());
    mpApplyButton->setEnabled(true);
    emit changed();
    bool autoAxisScale = false;
    if(mpCurrentPage == 0){
        return;
    }
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate(), QRect()), autoAxisScale);
}
void AnalysisDialog::changeRotate(){
    mpApplyButton->setEnabled(true);
    emit changed();
    bool autoAxisScale = false;
    if(mpCurrentPage == 0){
        return;
    }
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate(), QRect()), autoAxisScale);
}
void AnalysisDialog::changeCrop(){
    mpApplyButton->setEnabled(true);
    emit changed();
}

void AnalysisDialog::changeFromToComboBox(bool checked){
    mpApplyButton->setEnabled(true);
}

void AnalysisDialog::closeEvent(QCloseEvent *event){
    emit closed();
    event->accept();
}

int AnalysisDialog::fromIndex()const{
    return ui.fromComboBox->currentIndex();
}
int AnalysisDialog::toIndex()const{
    return ui.toComboBox->currentIndex();
}

bool AnalysisDialog::applyToOtherFiles()const{
    return ui.applyToOtherFiles->isChecked();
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

void AnalysisDialog::setMainPage(const Page &page){
    // Loading saved levels must not preview a mixture of two pages' settings.
    const QSignalBlocker high(ui.sliderHigh);
    const QSignalBlocker low(ui.sliderLow);
    mpCurrentPage = &page;
    setLevelHigh(page.levelHigh());
    setLevelLow(page.levelLow());
    setRotate(page.rotate());
    ui.crop->setChecked(!page.cropRect().isEmpty());
    if(!page.cropRect().isEmpty()){
        QRect rect = page.cropRect();
        ui.cropX->setValue(rect.x());
        ui.cropY->setValue(rect.y());
        ui.cropWidth->setValue(rect.width());
        ui.cropHeight->setValue(rect.height());
    }
    else{
        ui.cropX->setValue(0);
        ui.cropY->setValue(0);
        ui.cropWidth->setValue(0);
        ui.cropHeight->setValue(0);
    }
    analyze(page.convertedImage());
}

void AnalysisDialog::setCropRect(QRect cropRect){
    if(!ui.crop->isChecked()) return;
    ui.cropX->setValue(cropRect.x());
    ui.cropY->setValue(cropRect.y());
    ui.cropWidth->setValue(cropRect.width());
    ui.cropHeight->setValue(cropRect.height());
}

void AnalysisDialog::histogramMouseMoved(QMouseEvent *event){
    QPoint pos = event->pos();
    double key = floor(mpHistogramBars->keyAxis()->pixelToCoord(pos.x()));
    //mpMouseTracer->setBarsKey(key);
    double x, y;
    x = qBound(0., mpMouseTracer->position->key()   / mpHistogramBars->keyAxis()->range().size(), 0.75);
    y = qBound(0., 1. - mpMouseTracer->position->value() / mpHistogramBars->valueAxis()->range().size(), 0.9);// TopLeft origin
    mpMouseText->position->setCoords(x, y);
    mpMouseText->setText("(" + QString::number(mpMouseTracer->position->key()) + ", " + QString::number(mpMouseTracer->position->value()) + ")");
    ui.histogram->replot();
}

void AnalysisDialog::yAxisRangeChanged(const QCPRange &newRange)
{
    ui.histogram->yAxis->setRange(0, ui.histogram->yAxis->range().upper);
}
