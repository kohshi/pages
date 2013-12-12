#include "AnalysisDialog.h"

#include <external/qcustomplot/qcustomplot.h>

#include <QSlider>
#include <QCloseEvent>
#include <QFileInfo>
#include <QPushButton>
#include <QMouseEvent>
#include <QString>

const QString AnalysisDialog::CHART_NAMES[] = {"R", "G", "B", "Y"};
const Qt::GlobalColor AnalysisDialog::CHART_COLORS[] = {Qt::red, Qt::green, Qt::blue, Qt::gray};

AnalysisDialog::AnalysisDialog(QWidget *parent) :
    QDialog(parent)
{
    ui.setupUi(this);

    for(int i = 0; i < numColorHistogram; i++){
        mpHistogramBars[i] = new QCPBars(ui.histogram->xAxis, ui.histogram->yAxis);
        mpHistogramBars[i]->setName(CHART_NAMES[i]);
        mpHistogramBars[i]->setPen(QPen(CHART_COLORS[i]));
        mpHistogramBars[i]->setBrush(QBrush(CHART_COLORS[i]));
        ui.histogram->addPlottable(mpHistogramBars[i]);
    }
    ui.histogram->setAutoAddPlottableToLegend(true);
    ui.histogram->legend->setVisible(true);
    ui.histogram->legend->setSelectableParts(QCPLegend::spItems);
    // Moved legend to out of axis rect (complex!!)
    QCPLayoutGrid *subLayout = new QCPLayoutGrid;
    ui.histogram->plotLayout()->addElement(0, 1, subLayout);
    subLayout->addElement(0, 0, new QCPLayoutElement);
    subLayout->addElement(1, 0, ui.histogram->legend);
    subLayout->addElement(2, 0, new QCPLayoutElement);
    subLayout->setColumnStretchFactor(0, 0.01);
    subLayout->setRowStretchFactor(1, 0.01);
    ui.histogram->plotLayout()->setColumnStretchFactor(1, 0.01);

    QFont selectedFont;
    selectedFont.setBold(true);
    ui.histogram->legend->setSelectedFont(selectedFont);

    connect(ui.histogram, SIGNAL(legendClick(QCPLegend*,QCPAbstractLegendItem*,QMouseEvent*)), this, SLOT(toggleVisibility(QCPLegend*,QCPAbstractLegendItem*,QMouseEvent*)));


    mpMouseTracer = new QCPItemTracer(ui.histogram);
    ui.histogram->addItem(mpMouseTracer);
    mpMouseTracer->setBars(mpHistogramBars[Y]);
    mpMouseTracer->setGraphKey(0.0);
    mpMouseTracer->setStyle(QCPItemTracer::tsCircle);
    mpMouseTracer->setPen(QPen(Qt::red));
    mpMouseTracer->setBrush(Qt::red);
    mpMouseTracer->setSize(7);

    mpMouseText = new QCPItemText(ui.histogram);
    ui.histogram->addItem(mpMouseText);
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
    connect(ui.histogram, SIGNAL(mouseMove(QMouseEvent*)), this, SLOT(histogramMouseMoved(QMouseEvent*)));

    connect(mpApplyButton, SIGNAL(released()), this, SLOT(apply()));

    setWindowFlags(Qt::WindowStaysOnTopHint | windowFlags());
}

AnalysisDialog::~AnalysisDialog()
{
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

void AnalysisDialog::analyze(const QImage &image, bool axisAutoScale){
    QVector<double> keys(256);
    QVector< QVector<double> > samples(numColorHistogram);

    for(int i = 0; i < numColorHistogram; i++) samples[i].resize(256);
    for(int i = 0; i < keys.size(); i++){
        keys[i] = i;
        samples[Y][i] = 0;
        samples[R][i] = 0;
        samples[G][i] = 0;
        samples[B][i] = 0;
    }

    QImage small = image.scaled(QSize(image.width()/4, image.height()/4), Qt::KeepAspectRatio);
    for(int j = 0; j < small.height(); j++){
        for(int i = 0; i < small.width(); i++){
            QRgb rgb = image.pixel(i, j);
            int y = qBound(0, (int)(0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb) + 0.5), 255);
            samples[Y][y] += 1.0;
            samples[R][qRed(rgb)]   += 1.0;
            samples[G][qGreen(rgb)] += 1.0;
            samples[B][qBlue(rgb)]  += 1.0;
        }
    }
    for(int i = 0; i < numColorHistogram; i++) mpHistogramBars[i]->setData(keys, samples[i]);
    if(axisAutoScale) ui.histogram->rescaleAxes();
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
    bool autoAxisScale = false;
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate()), autoAxisScale);
}
void AnalysisDialog::changeLevelLow(){
    changeSpinBoxLow(ui.sliderLow->value());
    mpApplyButton->setEnabled(true);
    emit changed();
    bool autoAxisScale = false;
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate()), autoAxisScale);
}
void AnalysisDialog::changeRotate(){
    mpApplyButton->setEnabled(true);
    emit changed();
    bool autoAxisScale = false;
    analyze(Page::convertImage(mpCurrentPage->image(), levelHigh(), levelLow(), rotate()), autoAxisScale);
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

void AnalysisDialog::toggleVisibility(QCPLegend* legend,QCPAbstractLegendItem* item,QMouseEvent* event){
    if(!item) return;
    QCPPlottableLegendItem *plItem = qobject_cast<QCPPlottableLegendItem*>(item);
    if(!plItem) return;

    plItem->plottable()->setVisible(!plItem->plottable()->visible());
}

void AnalysisDialog::setPage(const Page &page){
    setLevelHigh(page.levelHigh());
    setLevelLow(page.levelLow());
    setRotate(page.rotate());
    analyze(page.editedImage());
    mpCurrentPage = &page;
}

void AnalysisDialog::histogramMouseMoved(QMouseEvent *event){
    QPoint pos = event->pos();
    double key = floor(mpHistogramBars[Y]->keyAxis()->pixelToCoord(pos.x()));
    mpMouseTracer->setBarsKey(key);
    double x, y;
    x = qBound(0., mpMouseTracer->position->key()   / mpHistogramBars[Y]->keyAxis()->range().size(), 0.75);
    y = qBound(0., 1. - mpMouseTracer->position->value() / mpHistogramBars[Y]->valueAxis()->range().size(), 0.9);// TopLeft origin
    mpMouseText->position->setCoords(x, y);
    mpMouseText->setText("(" + QString::number(mpMouseTracer->position->key()) + ", " + QString::number(mpMouseTracer->position->value()) + ")");
    ui.histogram->replot();
}
