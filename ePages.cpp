#include "ePages.h"
#include "ui_ePages.h"

#include <quazip/unzip.h>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipfileinfo.h>

#include "PageLabel.h"
#include "AnalysisDialog.h"
#include "InspectorDialog.h"

#include <QFileDialog>
#include <QString>
#include <QMessageBox>
#include <QImage>
#include <QimageReader>
#include <QPixmap>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QProgressDialog>
#include <QUrl>
#include <QGraphicsScene>
#include <QGraphicsPixmapItem>
#include <QCloseEvent>
#include <QSettings>
#include <QBuffer>
#include <QXmlStreamWriter>
#include <QtXml/QDomDocument>

#include <QDebug>


ePages::ePages(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::ePages)
{
    ui->setupUi(this);
    ui->menuBar->setEnabled(true);
    ui->menuBar->setVisible(true);

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    setGeometry(settings.value("geometory", QRect(100, 100, 640, 480)).toRect());

    mpMainScene = new QGraphicsScene(this);
    mpMainPixmapItem = new QGraphicsPixmapItem();
    mpMainScene->addItem(mpMainPixmapItem);
    ui->mainGraphicsView->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    ui->mainGraphicsView->setScene(mpMainScene);

    // File actions
    connect(ui->actionOpen,   SIGNAL(triggered()), this, SLOT(openFileDialog()));
    connect(ui->actionExport, SIGNAL(triggered()), this, SLOT(exportPages()));
    connect(ui->actionSave,   SIGNAL(triggered()), this, SLOT(save()));
    connect(ui->actionSaveAs, SIGNAL(triggered()), this, SLOT(saveAs()));

    // Edit actions
    connect(ui->actionAnalysis, SIGNAL(triggered()), this, SLOT(openAnalysisDialog()));
    connect(ui->actionInspector, SIGNAL(triggered()), this, SLOT(openInspectorDialog()));

    // View actions
    connect(ui->actionOneByOnePixelMapping, SIGNAL(triggered()), this, SLOT(oneByOnePixelMapping()));

    setAcceptDrops(true);

    mpAnalysisDialog = 0;
    mpInspectorDialog = 0;
    mpMainPage = 0;
}

ePages::~ePages()
{
    if(mpAnalysisDialog) delete mpAnalysisDialog;
    if(mpInspectorDialog) delete mpInspectorDialog;
    delete ui;
}

void ePages::openFile(QString fileName){

    QuaZip zipFile(fileName);
    zipFile.open(QuaZip::mdUnzip);
    if(!zipFile.isOpen()) return;

    // reset
    for(int i = 0; i < mPageLabels.size(); i++){
        delete mPageLabels[i];
    }
    mPageLabels.clear();
    mPages.clear();
    if(ui->listWidget->layout() != 0){
        delete ui->listWidget->layout();
    }
    mpMainPage = 0;

    // read files
    QuaZipFile file(&zipFile);

    QVBoxLayout *listLayout = new QVBoxLayout();
    ui->listWidget->setLayout(listLayout);

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, zipFile.getEntriesCount());
    progressDialog.setLabelText(fileName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    bool isFirstPicture = true;
    bool b;
    for(int i = 0, b = zipFile.goToFirstFile(); b; i++, b = zipFile.goToNextFile()){
        file.open(QIODevice::ReadOnly);
        if(!file.isOpen()) continue;

        QFileInfo fileInfo(file.getActualFileName());
        if(fileInfo.isDir()  || QString::compare(fileInfo.suffix(), "jpg", Qt::CaseInsensitive) || fileInfo.isHidden()){
            file.close();
            progressDialog.setValue(i);
            if(progressDialog.wasCanceled()){
                break;
            }
            continue;
        }

        Page page;
        page.setFileName(fileInfo.fileName());

        page.setImage(QImage::fromData(file.readAll()));
        QPixmap pixmap = QPixmap::fromImage(*page.image());

        PageLabel *label = new PageLabel();
        double aspect = (double)pixmap.width() / pixmap.height();
        double width = ui->listWidget->width() * 0.8;
        label->setPixmap(pixmap.scaled(QSize(width, (int)(width / aspect)), Qt::KeepAspectRatio));
        listLayout->addWidget(label);
        page.setPageLabel(label);

        connect(label, SIGNAL(clicked()), this, SLOT(changeMainLabel()));

        mPageLabels.push_back(label);
        mPages.push_back(page);

        if(isFirstPicture){
            // setup initial main view scale
            double marginFactor = 0.9;
            double scaleHorizontal = (double)ui->mainGraphicsView->width() / pixmap.width() * marginFactor;
            double scaleVertical   = (double)ui->mainGraphicsView->height() / pixmap.height() * marginFactor;
            double initialScale =  qMin(scaleHorizontal, scaleVertical);
            double scaleFactor = initialScale / ui->mainGraphicsView->currentScale();
            ui->mainGraphicsView->scale(scaleFactor, scaleFactor);

            setMainLabel(mPages[0]);
            isFirstPicture = false;
        }

        file.close();
        progressDialog.setValue(i);
        if(progressDialog.wasCanceled()){
            break;
        }
    }
    ui->listWidget->adjustSize();
    zipFile.close();

    if(mPages.size() > 0){
        ui->actionAnalysis->setEnabled(true);
        ui->actionInspector->setEnabled(true);
    }
}

void ePages::openXmlFile(QString xmlFileName){
    QFile file(xmlFileName);
    file.open(QIODevice::ReadOnly | QIODevice::Text);

    QDomDocument doc;
    doc.setContent(&file);
    QDomElement root = doc.documentElement();
    QDomNodeList sources = root.elementsByTagName("source");
    QString fileName = sources.at(0).toElement().text();
    QDomNodeList pages = root.elementsByTagName("page");

    openFile(fileName);
    mZipFileName = fileName;

    for(int i = 0; i < pages.size(); i++){
        QDomElement page = pages.at(i).toElement();
        QString sourceFileName = page.elementsByTagName("src").at(0).toElement().text();
        int levelHigh = page.attribute("levelHigh", "255").toInt();
        int levelLow =  page.attribute("levelLow", "0").toInt();
        for(int j = 0; j < mPages.size(); j++){
            if(sourceFileName == mPages[j].fileName()){
                mPages[j].setLevelHigh(levelHigh);
                mPages[j].setLevelLow(levelLow);
                if(j == 0) setMainLabel(mPages[0]);
                break;
            }
        }
    }

    file.close();
}

void ePages::openFileDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastOpenDir = settings.value("lastOpenDir", "~").toString();
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"), lastOpenDir, tr("Files (*.zip *.xml)"));
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if(suffix=="zip"){
        openFile(fileName);
        mZipFileName = fileName;
    } else if(suffix == "xml"){
        openXmlFile(fileName);
        mXmlFileName = fileName;
    } else return;

    updateActions();
    updateWinodowTitle();

    QFileInfo fileInfo(fileName);
    settings.setValue("lastOpenDir", fileInfo.absolutePath());
}

void ePages::openAnalysisDialog(){
    if(mpAnalysisDialog == 0){
        mpAnalysisDialog = new AnalysisDialog(this);
        connect(mpAnalysisDialog, SIGNAL(levelChanged()), this, SLOT(previewMainLabel()));
        connect(mpAnalysisDialog, SIGNAL(accepted()), this, SLOT(acceptPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(rejected()), this, SLOT(rejectPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(closed()),   this, SLOT(rejectPagePreference()));
    }

    if(ui->actionAnalysis->isChecked()){
        QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
        QPoint lastPos = settings.value("analysisDialogLastPosition", mpAnalysisDialog->pos()).toPoint();
        mpAnalysisDialog->setLevelHigh(mpMainPage->levelHigh());
        mpAnalysisDialog->setLevelLow(mpMainPage->levelLow());
        mpAnalysisDialog->open(*mpMainPage->image(), mPages);
        mpAnalysisDialog->move(lastPos);
        mpAnalysisDialog->show();
    } else {
        mpAnalysisDialog->hide();
    }

    updateActions();
}

void ePages::openInspectorDialog(){
    if(mpInspectorDialog == 0){
        mpInspectorDialog = new InspectorDialog(this);
        connect(mpInspectorDialog, SIGNAL(closed()), this, SLOT(closeInspectorDialog()));
    }

    if(ui->actionInspector->isChecked()){
        QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
        QPoint lastPos = settings.value("inspectorDialogLastPosition", mpInspectorDialog->pos()).toPoint();
        mpInspectorDialog->setPage(*mpMainPage);
        mpInspectorDialog->move(lastPos);
        mpInspectorDialog->show();
    } else {
        mpInspectorDialog->hide();
    }

    updateActions();
}

void ePages::exportPages(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastExportDir = settings.value("lastExportDir", "~").toString();

    QFileDialog fileDialog(this, "Choose export directory or zip file", lastExportDir);
    //FIXME: Following 2 lines are added to choose both directory and file in dialog on Mac.
    //       http://www.qtcentre.org/threads/34226-QFileDialog-select-multiple-directories?p=220108#post220108
    fileDialog.setFileMode(QFileDialog::DirectoryOnly);
    fileDialog.setOption(QFileDialog::DontUseNativeDialog, true);
    QString exportTarget;
     if(fileDialog.exec()){
         exportTarget = fileDialog.selectedFiles()[0];
     } else {
         return;
     }

    QFileInfo fileInfo(exportTarget);

    if(fileInfo.isDir()){
        exportPagesAsJpg(exportTarget);
        lastExportDir = fileInfo.absolutePath();
    } else if(fileInfo.suffix() == "zip"){
        exportPagesAsZip(exportTarget);
        lastExportDir = fileInfo.absoluteDir().absolutePath();
    }

    settings.setValue("lastExportDir", lastExportDir);
}

void ePages::exportPagesAsJpg(QString dirName){

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, mPages.size());
    progressDialog.setLabelText("Export to" + dirName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    for(int i = 0; i < mPages.size(); i++){
        QImage image = convertImage(mPages[i].image(), mPages[i].levelHigh(), mPages[i].levelLow());
        QFileInfo fileInfo(mPages[i].fileName());
        QString outputFileName = dirName + "/" + fileInfo.fileName();
        image.save(outputFileName, 0, -1);
        progressDialog.setValue(i);
        if(progressDialog.wasCanceled()){
            break;
        }
    }
}

void ePages::exportPagesAsZip(QString fileName){

    QuaZip zipfile(fileName);
    zipfile.setFileNameCodec("UTF-8");
    zipfile.open(QuaZip::mdCreate);
    QuaZipFile file(&zipfile);
    QFileInfo fileInfo(fileName);

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, mPages.size());
    progressDialog.setLabelText("Export to" + fileName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    for(int i = 0; i < mPages.size(); i++){
        file.open(QIODevice::WriteOnly, QuaZipNewInfo(fileInfo.baseName() + "/" + mPages[i].fileName()));

        QImage image = convertImage(mPages[i].image(), mPages[i].levelHigh(), mPages[i].levelLow());

        QByteArray array;
        QBuffer buffer(&array);
        image.save(&buffer, "JPEG");

        file.write(array);
        file.close();

        progressDialog.setValue(i);
        if(progressDialog.wasCanceled()){
            break;
        }
    }

    zipfile.close();
}

void ePages::save(){
    saveXmlFile(mXmlFileName);
    updateActions();
    updateWinodowTitle();
}

void ePages::saveAs(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastSaveDir = settings.value("lastSaveDir", "~").toString();
    QString xmlFileName = QFileDialog::getSaveFileName(this, tr("Save file"), lastSaveDir, tr("XML (*.xml)"));
    saveXmlFile(xmlFileName);
    mXmlFileName = xmlFileName;

    updateActions();
    updateWinodowTitle();

    QFileInfo fileInfo(mXmlFileName);
    settings.setValue("lastSaveDir", fileInfo.absolutePath());
}

void ePages::saveXmlFile(QString fileName){
    QFile file(fileName);
    file.open(QIODevice::WriteOnly | QIODevice::Text);

    QXmlStreamWriter writer(&file);
    writer.setAutoFormatting(true);
    writer.writeStartDocument();
    writer.writeStartElement("ePages");
    writer.writeTextElement("source", mZipFileName);

    for(int i = 0; i < mPages.size(); i++){
        writer.writeStartElement("page");
        writer.writeAttribute("levelHigh", QString::number(mPages[i].levelHigh()));
        writer.writeAttribute("levelLow",  QString::number(mPages[i].levelLow()));
        writer.writeTextElement("src", mPages[i].fileName());
        writer.writeEndElement();//page
    }

    writer.writeEndElement();//ePages
    writer.writeEndDocument();

    file.close();
}

void ePages::dragEnterEvent(QDragEnterEvent *event){
    event->accept();
}

void ePages::dropEvent(QDropEvent *event){
    QUrl url = event->mimeData()->urls()[0];
    QString fileName = url.toLocalFile();
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if(suffix=="zip"){
        openFile(fileName);
        mZipFileName = fileName;
    } else if(suffix == "xml"){
        openXmlFile(fileName);
        mXmlFileName = fileName;
    } else return;

    updateActions();
    updateWinodowTitle();

    event->acceptProposedAction();
}

void ePages::closeEvent(QCloseEvent *){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue( "geometory", geometry() );
}

void ePages::changeMainLabel(){
    PageLabel *label = qobject_cast<PageLabel*>(sender());
    for(int i = 0; i < mPages.size(); i++){
        if(mPages[i].pageLabel() == label){
            setMainLabel(mPages[i]);
            break;
        }
    }
}

void ePages::setMainLabel(Page &page){
    QImage image = convertImage(page.image(), page.levelHigh(), page.levelLow());
    QPixmap pixmap = QPixmap::fromImage(image);
    mpMainPixmapItem->setPixmap(pixmap);
    ui->mainGraphicsView->setSceneRect(0, 0, pixmap.width(), pixmap.height());
    Page *previousMainPage = mpMainPage;
    mpMainPage =  &page;

    // update selected frame
    if(previousMainPage != 0) previousMainPage->pageLabel()->setFrameStyle(QFrame::NoFrame);
    mpMainPage->pageLabel()->setFrameStyle(QFrame::Panel | QFrame::Plain);
    mpMainPage->pageLabel()->setLineWidth(3);

    if(ui->actionAnalysis->isChecked()){
        mpAnalysisDialog->setLevelHigh(mpMainPage->levelHigh());
        mpAnalysisDialog->setLevelLow(mpMainPage->levelLow());
        mpAnalysisDialog->analyze(*mpMainPage->image());
    }

    if(ui->actionInspector->isChecked()){
        mpInspectorDialog->setPage(*mpMainPage);
    }
}

void ePages::previewMainLabel(){
    if(mpAnalysisDialog == 0 || !mpAnalysisDialog->isVisible()) return;

    int high =   mpAnalysisDialog->levelHigh();
    int low =    mpAnalysisDialog->levelLow();
    QImage image = convertImage(mpMainPage->image(), high, low);

    QPixmap pixmap = QPixmap::fromImage(image);
    mpMainPixmapItem->setPixmap(pixmap);
}

void ePages::acceptPagePreference(){
    mpMainPage->setLevelHigh(mpAnalysisDialog->levelHigh());
    mpMainPage->setLevelLow(mpAnalysisDialog->levelLow());

    if(mpAnalysisDialog->applyThisOtherFiles()){
        QList<Page>::Iterator it;
        QList<Page>::Iterator from, to;

        for(it = mPages.begin(); it != mPages.end(); it++){
            if(mpAnalysisDialog->fromFileName() == it->fileName()){
                from = it;
            }
            if(mpAnalysisDialog->toFileName() == it->fileName()){
                to = it;
            }
        }
        if(from <= to){
            for(it = from; it <= to; it++){
                it->setLevelHigh(mpAnalysisDialog->levelHigh());
                it->setLevelLow(mpAnalysisDialog->levelLow());
            }
        }
    }

    if(!mXmlFileName.isEmpty()){
        setWindowTitle("ePages [" + mXmlFileName + "*]");
    }

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("analysisDialogLastPosition", mpAnalysisDialog->pos());
    ui->actionAnalysis->setChecked(false);
}

void ePages::rejectPagePreference(){
    QImage image = convertImage(mpMainPage->image(), mpMainPage->levelHigh(), mpMainPage->levelLow());
    QPixmap pixmap = QPixmap::fromImage(image);
    mpMainPixmapItem->setPixmap(pixmap);

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("analysisDialogLastPosition", mpAnalysisDialog->pos());
    ui->actionAnalysis->setChecked(false);
}

void ePages::closeInspectorDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("inspectorDialogLastPosition", mpInspectorDialog->pos());
    ui->actionInspector->setChecked(false);
}

void ePages::oneByOnePixelMapping(){
    double scale = ui->mainGraphicsView->currentScale();
    ui->mainGraphicsView->scale(1.0 / scale, 1.0 / scale);
}


QImage ePages::convertImage(const QImage *srcImage, int high, int low){

    QImage image(srcImage->size(), QImage::Format_RGB32);

    for(int j = 0; j < image.height(); j++){
        for(int i = 0; i < image.width(); i++){
            QRgb rgb = srcImage->pixel(i, j);
            double y =  0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb);
            double u = -0.169 * qRed(rgb) - 0.331 * qGreen(rgb) + 0.500 * qBlue(rgb);
            double v =  0.500 * qRed(rgb) - 0.419 * qGreen(rgb) - 0.081 * qBlue(rgb);

            if(y < low){
                y = 0.0;
            } else if (high <= y){
                y = 255.0;
            } else {
                y = 255.0 * y / (double)(high - low) - 255.0 * low / (double)(high - low);
            }

            int r = qBound(0, (int)(1.000 * y             + 1.402 * v + 0.5), 255);
            int g = qBound(0, (int)(1.000 * y - 0.344 * u - 0.714 * v      ), 255);
            int b = qBound(0, (int)(1.000 * y + 1.772 * u                  ), 255);
            image.setPixel(i, j, qRgb(r, g, b));
        }
    }
    return image;
}

void ePages::keyPressEvent(QKeyEvent *event){
    if(!ui->mainGraphicsView->hasFocus()){
        event->accept();
        return;
    }

    if(!(event->key() == Qt::Key_Down || event->key() == Qt::Key_Up)){
        event->accept();
        return;
    }

    for(int i = 0; i < mPages.size(); i++){
        if(mpMainPage == &mPages[i]){
            switch(event->key()){
            case Qt::Key_Down:
                if(i+1 < mPages.size()){
                    setMainLabel(mPages[i+1]);
                }
                break;
            case Qt::Key_Up:
                if(i-1 >= 0){
                    setMainLabel(mPages[i-1]);
                }
                break;
            default: break;
            }
            break;
        }
    }
}

void ePages::updateActions(){
    ui->actionSave->setEnabled(!mXmlFileName.isEmpty());
}

void ePages::updateWinodowTitle(){
    QString title = "ePages";
    if(!mXmlFileName.isEmpty()){
        title += "[" + mXmlFileName + "]";
    }
    setWindowTitle(title);
}
