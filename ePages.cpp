#include "ePages.h"
#include "ui_ePages.h"

#include <quazip/unzip.h>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipfileinfo.h>
#include <poppler/cpp/poppler-document.h>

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
#include <QGraphicsRectItem>
#include <QCloseEvent>
#include <QSettings>
#include <QBuffer>
#include <QFileInfoList>
#if QT_VERSION < QT_VERSION_CHECK(5, 0, 0)
#include <QPrinter>
#endif
#include <QPainter>
#include <QXmlStreamWriter>
#include <QtXml/QDomDocument>

#include <QDebug>

const double ePages::FIT_TO_WINDOW_MARGIN_FACTOR = 0.9;

ePages::ePages(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::ePages)
{
    ui->setupUi(this);
    ui->menuBar->setEnabled(true);
    ui->menuBar->setVisible(true);

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    setGeometry(settings.value("geometory", QRect(100, 100, 640, 480)).toRect());

    // File actions
    connect(ui->actionOpen,   SIGNAL(triggered()), this, SLOT(openFileDialog()));
    connect(ui->actionExportToDir, SIGNAL(triggered()), this, SLOT(openExportToDirDialog()));
    connect(ui->actionExportToFile, SIGNAL(triggered()), this, SLOT(openExportToFileDialog()));
    connect(ui->actionSave,   SIGNAL(triggered()), this, SLOT(save()));
    connect(ui->actionSaveAs, SIGNAL(triggered()), this, SLOT(saveAs()));

    // Edit actions
    connect(ui->actionAnalysis, SIGNAL(triggered()), this, SLOT(openAnalysisDialog()));
    connect(ui->actionInspector, SIGNAL(triggered()), this, SLOT(openInspectorDialog()));

    // View actions
    connect(ui->actionOneByOnePixelView, SIGNAL(triggered()), this, SLOT(oneByOnePixelView()));
    connect(ui->actionFitToWindow, SIGNAL(triggered()), this, SLOT(fitToWindow()));

    connect(ui->mainGraphicsView, SIGNAL(cropRectChanged()), this, SLOT(updateCropRect()));

    setAcceptDrops(true);

    ui->listScrollArea->installEventFilter(this);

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

void ePages::openFileOrDir(QString fileName){

    // reset
    mSourceName = mXmlFileName = "";

    for(int i = 0; i < mPageLabels.size(); i++){
        delete mPageLabels[i];
    }
    mPageLabels.clear();
    mPages.clear();
    while(ui->listLayout->takeAt(0) != 0){
    }

    mpMainPage = 0;

    // open
    QFileInfo fileInfo(fileName);
    QString suffix = fileInfo.suffix().toLower();

    if(fileInfo.isDir()){
        openDir(fileName);
        mSourceName = fileName;
    } else if(suffix == "zip" || suffix == "cbz"){
        openZipFile(fileName);
        mSourceName = fileName;
    } else if(suffix == "pdf"){
        openPdfFile(fileName);
        mSourceName = fileName;
    } else if(suffix == "xml"){
        openXmlFile(fileName);
        mXmlFileName = fileName;
    } else return;

    updateActions();
    updateWinodowTitle();

    if(ui->actionAnalysis->isChecked()){
        openAnalysisDialog();
    }
}

void ePages::openZipFile(QString fileName){

    QuaZip zipFile(fileName);
    zipFile.open(QuaZip::mdUnzip);
    if(!zipFile.isOpen()) return;

    // read files
    QuaZipFile file(&zipFile);

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, zipFile.getEntriesCount());
    progressDialog.setLabelText(fileName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    bool isFirstPicture = true;
    for(int i = 0, b = zipFile.goToFirstFile(); b; i++, b = zipFile.goToNextFile()){
        file.open(QIODevice::ReadOnly);
        if(!file.isOpen()) continue;

        QFileInfo fileInfo(file.getActualFileName());
        QString suffix = fileInfo.suffix().toLower();
        if(fileInfo.isDir() || fileInfo.isHidden() || !supportedExtensions().contains(suffix)){
            file.close();
            progressDialog.setValue(i);
            if(progressDialog.wasCanceled()){
                break;
            }
            continue;
        }

        // create Page and PageLabel
        Page page;
        page.setFileName(fileInfo.fileName());
        page.setImage(QImage::fromData(file.readAll()));
        QPixmap pixmap = QPixmap::fromImage(*page.image());

        PageLabel *label = new PageLabel();
        double aspect = (double)pixmap.width() / pixmap.height();
        double labelWidth = ui->listWidget->width() * 0.8;
        label->setPixmap(pixmap.scaled(QSize(labelWidth, (int)(labelWidth / aspect)), Qt::KeepAspectRatio));
        ui->listLayout->addWidget(label);
        page.setPageLabel(label);

        connect(label, SIGNAL(clicked()), this, SLOT(changeMainLabel()));

        mPageLabels.push_back(label);
        mPages.push_back(page);

        if(isFirstPicture){
            // setup initial main view scale

            double scaleHorizontal = (double)ui->mainGraphicsView->width() / pixmap.width() * FIT_TO_WINDOW_MARGIN_FACTOR;
            double scaleVertical   = (double)ui->mainGraphicsView->height() / pixmap.height() * FIT_TO_WINDOW_MARGIN_FACTOR;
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
    zipFile.close();
}

void ePages::openPdfFile(QString fileName){
    // poppler::document *doc = poppler::document::load_from_file(fileName);
    // if(doc == 0) return;

    // QProgressDialog progressDialog(this);
    // progressDialog.setRange(0, doc->numPages());
    // progressDialog.setLabelText(fileName);
    // progressDialog.setAutoClose(true);
    // progressDialog.setWindowModality(Qt::WindowModal);
    // progressDialog.show();

    // QFileInfo fileInfo(fileName);

    // bool isFirstPicture = true;
    // for(int pageNum = 0; pageNum < doc->numPages(); pageNum++){
    //     poppler::page *pdfPage = doc->page(pageNum);

    //     // create Page and PageLabel
    //     Page page;
    //     page.setFileName(fileInfo.baseName()+QString::number(pageNum));
    //     QImage image = pdfPage->renderToImage();
    //     page.setImage(image.copy());
    //     QPixmap pixmap = QPixmap::fromImage(*page.image());

    //     PageLabel *label = new PageLabel();
    //     double aspect = (double)pixmap.width() / pixmap.height();
    //     double labelWidth = ui->listWidget->width() * 0.8;
    //     label->setPixmap(pixmap.scaled(QSize(labelWidth, (int)(labelWidth / aspect)), Qt::KeepAspectRatio));
    //     ui->listLayout->addWidget(label);
    //     page.setPageLabel(label);

    //     connect(label, SIGNAL(clicked()), this, SLOT(changeMainLabel()));

    //     mPageLabels.push_back(label);
    //     mPages.push_back(page);

    //     if(isFirstPicture){
    //         // setup initial main view scale

    //         double scaleHorizontal = (double)ui->mainGraphicsView->width() / pixmap.width() * FIT_TO_WINDOW_MARGIN_FACTOR;
    //         double scaleVertical   = (double)ui->mainGraphicsView->height() / pixmap.height() * FIT_TO_WINDOW_MARGIN_FACTOR;
    //         double initialScale =  qMin(scaleHorizontal, scaleVertical);
    //         double scaleFactor = initialScale / ui->mainGraphicsView->currentScale();
    //         ui->mainGraphicsView->scale(scaleFactor, scaleFactor);

    //         setMainLabel(mPages[0]);
    //         isFirstPicture = false;
    //     }

    //     delete pdfPage;
    //     progressDialog.setValue(pageNum);
    //     if(progressDialog.wasCanceled()){
    //         break;
    //     }
    // }
    // delete doc;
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

    openFileOrDir(fileName);
    mSourceName = fileName;

    for(int i = 0; i < pages.size(); i++){
        QDomElement page = pages.at(i).toElement();
        QString sourceFileName = page.elementsByTagName("src").at(0).toElement().text();
        int levelHigh = page.attribute("levelHigh", "255").toInt();
        int levelLow =  page.attribute("levelLow", "0").toInt();
        double rotate = page.attribute("rotate", "0.0").toDouble();
        int cropX = page.attribute("cropX", "0").toInt();
        int cropY = page.attribute("cropY", "0").toInt();
        int cropWidth = page.attribute("cropWidth", "0").toInt();
        int cropHeight= page.attribute("cropHeight", "0").toInt();
        for(int j = 0; j < mPages.size(); j++){
            if(sourceFileName == mPages[j].fileName()){
                mPages[j].setLevelHigh(levelHigh);
                mPages[j].setLevelLow(levelLow);
                mPages[j].setRotate(rotate);
                mPages[j].setCropRect(QRect(cropX, cropY, cropWidth, cropHeight));
                if(j == 0) setMainLabel(mPages[0]);
                break;
            }
        }
    }

    file.close();
}

void ePages::openDir(QString dirName){

    QDir dir(dirName);

    if(!dir.exists()) return;

    const QFileInfoList fileInfoList = dir.entryInfoList(QDir::Files, QDir::Name);

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, fileInfoList.size());
    progressDialog.setLabelText(dirName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    bool isFirstPicture = true;
    int progressCount = 0;
    foreach(QFileInfo fileInfo, fileInfoList){

        QString suffix = fileInfo.suffix().toLower();
        if(fileInfo.isDir() || fileInfo.isHidden() || !supportedExtensions().contains(suffix)){
            progressDialog.setValue(progressCount++);
            if(progressDialog.wasCanceled()){
                break;
            }
            continue;
        }

        // create Page and PageLabel
        QImage image(fileInfo.absoluteFilePath());
        Page page;
        page.setFileName(fileInfo.fileName());
        page.setImage(image);
        QPixmap pixmap = QPixmap::fromImage(*page.image());

        PageLabel *label = new PageLabel();
        double aspect = (double)pixmap.width() / pixmap.height();
        double labelWidth = ui->listWidget->width() * 0.8;
        label->setPixmap(pixmap.scaled(QSize(labelWidth, (int)(labelWidth / aspect)), Qt::KeepAspectRatio));
        ui->listLayout->addWidget(label);
        page.setPageLabel(label);

        connect(label, SIGNAL(clicked()), this, SLOT(changeMainLabel()));

        mPageLabels.push_back(label);
        mPages.push_back(page);

        if(isFirstPicture){
            // setup initial main view scale

            double scaleHorizontal = (double)ui->mainGraphicsView->width() / pixmap.width() * FIT_TO_WINDOW_MARGIN_FACTOR;
            double scaleVertical   = (double)ui->mainGraphicsView->height() / pixmap.height() * FIT_TO_WINDOW_MARGIN_FACTOR;
            double initialScale =  qMin(scaleHorizontal, scaleVertical);
            double scaleFactor = initialScale / ui->mainGraphicsView->currentScale();
            ui->mainGraphicsView->scale(scaleFactor, scaleFactor);

            isFirstPicture = false;
        }

        setMainLabel(mPages[0]);
        progressDialog.setValue(progressCount++);
        if(progressDialog.wasCanceled()){
            break;
        }
    }
}


void ePages::openFileDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastOpenDir = settings.value("lastOpenDir", "~").toString();
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"), lastOpenDir, tr("Files (*.zip *.cbz *.xml *.pdf)"));
    if(fileName.isNull()) return;

    openFileOrDir(fileName);

    QFileInfo fileInfo(fileName);
    settings.setValue("lastOpenDir", fileInfo.absolutePath());
}

void ePages::openAnalysisDialog(){
    if(mpAnalysisDialog == 0){
        mpAnalysisDialog = new AnalysisDialog(this);
        connect(mpAnalysisDialog, SIGNAL(changed()), this, SLOT(previewPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(accepted()), this, SLOT(acceptPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(applied()), this, SLOT(applyPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(rejected()), this, SLOT(rejectPagePreference()));
        connect(mpAnalysisDialog, SIGNAL(closed()),   this, SLOT(rejectPagePreference()));
    }

    if(ui->actionAnalysis->isChecked()){
        QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
        QPoint lastPos = settings.value("analysisDialogLastPosition", mpAnalysisDialog->pos()).toPoint();
        ui->mainGraphicsView->setCropRectEnabled(!mpMainPage->cropRect().isEmpty());
        ui->mainGraphicsView->setCropRect(mpMainPage->cropRect());
        mpAnalysisDialog->setMainPage(*mpMainPage);
        mpAnalysisDialog->open(*mpMainPage->image(), mPages);
        mpAnalysisDialog->move(lastPos);
        mpAnalysisDialog->show();
    } else {
        mpAnalysisDialog->close();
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
        mpInspectorDialog->setMainPage(*mpMainPage);
        mpInspectorDialog->move(lastPos);
        mpInspectorDialog->show();
    } else {
        mpInspectorDialog->hide();
    }

    updateActions();
}

void ePages::openExportToDirDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    QString lastExportDir = settings.value("lastExportDir", "~").toString();

    QString exportDir = QFileDialog::getExistingDirectory(this, "Choose export directory", lastExportDir);
    if(exportDir.isNull()) return;

    exportPagesAsJpg(exportDir);
    lastExportDir = QFileInfo(exportDir).absolutePath();
    settings.setValue("lastExportDir", lastExportDir);
}

void ePages::openExportToFileDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    QString lastExportDir = settings.value("lastExportDir", "~").toString();

    QString exportFile = QFileDialog::getSaveFileName(this, "Choose export zip/pdf file", lastExportDir, tr("Images (*.zip *.cbz)"));
    if(exportFile.isNull()) return;

    QFileInfo fileInfo(exportFile);
    QString suffix = fileInfo.suffix().toLower();
    if(suffix == "zip" || suffix == "cbz"){
        exportPagesAsZip(exportFile);
    }
    else if(suffix == "pdf"){
        exportPagesAsPdf(exportFile);
    }
    else{// default is zip
        if(QFileInfo(exportFile).suffix() != "zip") exportFile += ".zip";
        exportPagesAsZip(exportFile);
    }

    lastExportDir = QFileInfo(exportFile).absolutePath();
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
        QImage image = mPages[i].convertedImage();

        // fill white transparent pixels
        for(int j = 0; j < image.height(); j++){
            for(int k = 0; k < image.width(); k++){
                if(qAlpha(image.pixel(k, j)) < 255){
                    image.setPixel(k, j, qRgb(255, 255, 255));
                }
            }
        }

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

        QImage image = mPages[i].convertedImage();

        // fill white transparent pixels
        for(int j = 0; j < image.height(); j++){
            for(int k = 0; k < image.width(); k++){
                if(qAlpha(image.pixel(k, j)) < 255){
                    image.setPixel(k, j, qRgb(255, 255, 255));
                }
            }
        }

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

void ePages::exportPagesAsPdf(QString fileName){
    (void)fileName;
/*     QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setPageMargins(0, 0, 0, 0, QPrinter::Point);
    printer.setOutputFileName(fileName);
    printer.setResolution(72);
    QPainter painter;

    QProgressDialog progressDialog(this);
    progressDialog.setRange(0, mPages.size());
    progressDialog.setLabelText("Export to" + fileName);
    progressDialog.setAutoClose(true);
    progressDialog.setWindowModality(Qt::WindowModal);
    progressDialog.show();

    for(int i = 0; i < mPages.size(); i++){
        QImage image = mPages[i].convertedImage();

        // fill white transparent pixels
        for(int j = 0; j < image.height(); j++){
            for(int k = 0; k < image.width(); k++){
                if(qAlpha(image.pixel(k, j)) < 255){
                    image.setPixel(k, j, qRgb(255, 255, 255));
                }
            }
        }

        printer.setPaperSize(image.size(), QPrinter::Point);
        if(i == 0){
            painter.begin(&printer);
        }
        else{
            printer.newPage();
        }
        painter.drawImage(0, 0, image);

        progressDialog.setValue(i);
        if(progressDialog.wasCanceled()){
            break;
        }
    } */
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
    if(xmlFileName.isNull()) return;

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
    writer.writeTextElement("source", mSourceName);

    for(int i = 0; i < mPages.size(); i++){
        writer.writeStartElement("page");
        writer.writeAttribute("levelHigh", QString::number(mPages[i].levelHigh()));
        writer.writeAttribute("levelLow",  QString::number(mPages[i].levelLow()));
        writer.writeAttribute("rotate",  QString::number(mPages[i].rotate()));
        writer.writeAttribute("cropX", QString::number(mPages[i].cropRect().x()));
        writer.writeAttribute("cropY", QString::number(mPages[i].cropRect().y()));
        writer.writeAttribute("cropWidth",  QString::number(mPages[i].cropRect().width()));
        writer.writeAttribute("cropHeight", QString::number(mPages[i].cropRect().height()));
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
    QString fileOrDirName = url.toLocalFile();

    openFileOrDir(fileOrDirName);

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
    QImage image;
    if(mpAnalysisDialog == 0){
        image = *page.image();
    }
    else {
        int high = mpAnalysisDialog->levelHigh();
        int low = mpAnalysisDialog->levelLow();
        double rot = mpAnalysisDialog->rotate();

        image = Page::convertImage(page.image(), high, low, rot, QRect());
    }
    QPixmap pixmap = QPixmap::fromImage(image);
    ui->mainGraphicsView->setPixmap(pixmap);
    Page *previousMainPage = mpMainPage;
    mpMainPage =  &page;

    // update selected frame
    if(previousMainPage && previousMainPage->valid()){
        previousMainPage->pageLabel()->setFrameStyle(QFrame::NoFrame);
    }
    mpMainPage->pageLabel()->setFrameStyle(QFrame::Panel | QFrame::Plain);
    mpMainPage->pageLabel()->setLineWidth(3);
    ui->listScrollArea->ensureWidgetVisible(mpMainPage->pageLabel());

    if(ui->actionAnalysis->isChecked()){
        ui->mainGraphicsView->setCropRectEnabled(!mpMainPage->cropRect().isEmpty());
        ui->mainGraphicsView->setCropRect(mpMainPage->cropRect());
        mpAnalysisDialog->setMainPage(*mpMainPage);
    }

    if(ui->actionInspector->isChecked()){
        mpInspectorDialog->setMainPage(*mpMainPage);
    }
}

void ePages::previewPagePreference(){
    if(mpAnalysisDialog == 0 || !mpAnalysisDialog->isVisible()) return;

    int high = mpAnalysisDialog->levelHigh();
    int low = mpAnalysisDialog->levelLow();
    double rot = mpAnalysisDialog->rotate();
    ui->mainGraphicsView->setCropRectEnabled(mpAnalysisDialog->isCropRectEnabled());
    ui->mainGraphicsView->setCropRect(mpAnalysisDialog->cropRect());

    QImage image = Page::convertImage(mpMainPage->image(), high, low, rot, QRect());

    QPixmap pixmap = QPixmap::fromImage(image);
    ui->mainGraphicsView->setPixmap(pixmap);
}

void ePages::acceptPagePreference(){
    applyPagePreference();

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("analysisDialogLastPosition", mpAnalysisDialog->pos());
    ui->actionAnalysis->setChecked(false);
}

void ePages::applyPagePreference(){
    mpMainPage->setLevelHigh(mpAnalysisDialog->levelHigh());
    mpMainPage->setLevelLow(mpAnalysisDialog->levelLow());
    mpMainPage->setRotate(mpAnalysisDialog->rotate());
    mpMainPage->setCropRect(mpAnalysisDialog->cropRect());

    if(mpAnalysisDialog->applyToOtherFiles()){
        QList<Page>::Iterator it;
        QList<Page>::Iterator from, to;
        enum EvenOdd evenOdd = mpAnalysisDialog->filterPage();

        for(it = mPages.begin(); it != mPages.end(); it++){
            if(mpAnalysisDialog->fromFileName() == it->fileName()){
                from = it;
            }
            if(mpAnalysisDialog->toFileName() == it->fileName()){
                to = it;
            }
        }
        if(from <= to){
            switch(evenOdd){
            case All:
            default:
                for(it = from; it <= to; it++){
                    it->setLevelHigh(mpAnalysisDialog->levelHigh());
                    it->setLevelLow(mpAnalysisDialog->levelLow());
                    it->setRotate(mpAnalysisDialog->rotate());
                    it->setCropRect(mpAnalysisDialog->cropRect());
                }
                break;
            case Even:
                for(it = from; it <= to; it++){
                    int pageNum = it - mPages.begin() + 1;// pageNum is 1 origin
                    if(pageNum % 2 == 0){
                        it->setLevelHigh(mpAnalysisDialog->levelHigh());
                        it->setLevelLow(mpAnalysisDialog->levelLow());
                        it->setRotate(mpAnalysisDialog->rotate());
                        it->setCropRect(mpAnalysisDialog->cropRect());
                    }
                }
                break;
            case Odd:
                for(it = from; it <= to; it++){
                    int pageNum = it - mPages.begin() + 1;// pageNum is 1 origin
                    if(pageNum % 2 == 1){
                        it->setLevelHigh(mpAnalysisDialog->levelHigh());
                        it->setLevelLow(mpAnalysisDialog->levelLow());
                        it->setRotate(mpAnalysisDialog->rotate());
                        it->setCropRect(mpAnalysisDialog->cropRect());
                    }
                }
                break;
            }
        }
    }

    if(!mXmlFileName.isEmpty()){
        setWindowTitle("ePages [" + mXmlFileName + "*]");
    }
}


void ePages::rejectPagePreference(){
    int high = mpAnalysisDialog->levelHigh();
    int low = mpAnalysisDialog->levelLow();
    double rot = mpAnalysisDialog->rotate();

    QImage image = Page::convertImage(mpMainPage->image(), high, low, rot, QRect());
    QPixmap pixmap = QPixmap::fromImage(image);
    ui->mainGraphicsView->setPixmap(pixmap);

    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("analysisDialogLastPosition", mpAnalysisDialog->pos());
    ui->actionAnalysis->setChecked(false);
}

void ePages::closeInspectorDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("inspectorDialogLastPosition", mpInspectorDialog->pos());
    ui->actionInspector->setChecked(false);
}

void ePages::oneByOnePixelView(){
    double scale = ui->mainGraphicsView->currentScale();
    ui->mainGraphicsView->scale(1.0 / scale, 1.0 / scale);
}

void ePages::fitToWindow(){
    QPixmap pixmap = QPixmap::fromImage(*mpMainPage->image());

    double scaleHorizontal = (double)ui->mainGraphicsView->width() / pixmap.width() * FIT_TO_WINDOW_MARGIN_FACTOR;
    double scaleVertical   = (double)ui->mainGraphicsView->height() / pixmap.height() * FIT_TO_WINDOW_MARGIN_FACTOR;
    double scaleToFit =  qMin(scaleHorizontal, scaleVertical);
    double scaleFactor = scaleToFit / ui->mainGraphicsView->currentScale();
    ui->mainGraphicsView->scale(scaleFactor, scaleFactor);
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
    ui->actionAnalysis->setEnabled(mPages.size() > 0);
    ui->actionInspector->setEnabled(mPages.size() > 0);
}

void ePages::updateWinodowTitle(){
    QString title = "ePages";
    if(!mXmlFileName.isEmpty()){
        title += "[" + mXmlFileName + "]";
    }
    setWindowTitle(title);
}

void ePages::updateCropRect(){
    if(ui->actionAnalysis->isChecked()){
        mpAnalysisDialog->setCropRect(ui->mainGraphicsView->cropRect().toRect());
    }
}

bool ePages::eventFilter(QObject *obj, QEvent *event){
    if (event->type() == QEvent::KeyPress) {
         QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
         for(int i = 0; i < mPages.size(); i++){
             if(mpMainPage == &mPages[i]){
                 switch(keyEvent->key()){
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
         return true;
     } else {
         // standard event processing
         return QObject::eventFilter(obj, event);
     }
}
