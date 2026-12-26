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
#include <QSaveFile>
#include <QStatusBar>
#include <QMimeData>
#include <poppler/cpp/poppler-page.h>
#include <poppler/cpp/poppler-page-renderer.h>
#include <memory>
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
#include <QPdfWriter>
#include <QSet>
#include <QFileInfoList>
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
    updateActions();
}

ePages::~ePages()
{
    if(mpAnalysisDialog) delete mpAnalysisDialog;
    if(mpInspectorDialog) delete mpInspectorDialog;
    delete ui;
}

namespace {
const QStringList supportedExtensions{"jpg", "jpeg", "png", "bmp"};

void appendImage(QList<Page> &pages, const QString &name, const QImage &image){
    if(image.isNull()) return;
    Page page;
    page.setFileName(name);
    page.setImage(image);
    pages.append(page);
}

void readDirectory(const QString &path, QProgressDialog &progress, QList<Page> &pages){
    const auto files = QDir(path).entryInfoList(QDir::Files, QDir::Name);
    progress.setMaximum(files.size());
    int count = 0;
    for(const auto &file : files){
        progress.setValue(count++);
        if(progress.wasCanceled()) return;
        if(supportedExtensions.contains(file.suffix().toLower()))
            appendImage(pages, file.fileName(), QImage(file.absoluteFilePath()));
    }
}

void readArchive(const QString &path, QProgressDialog &progress, QList<Page> &pages){
    QuaZip zip(path);
    if(!zip.open(QuaZip::mdUnzip)) return;
    progress.setMaximum(zip.getEntriesCount());
    int count = 0;
    for(bool more = zip.goToFirstFile(); more; more = zip.goToNextFile()){
        progress.setValue(count++);
        if(progress.wasCanceled()) return;
        const QString entry = zip.getCurrentFileName();
        const QFileInfo info(entry);
        if(entry.endsWith('/') || info.fileName().startsWith('.') ||
           !supportedExtensions.contains(info.suffix().toLower())) continue;

        QuaZipFile file(&zip);
        if(!file.open(QIODevice::ReadOnly)) continue;
        const QImage image = QImage::fromData(file.readAll());
        file.close();
        if(file.getZipError() == UNZ_OK) appendImage(pages, info.fileName(), image);
    }
}

void readPdf(const QString &path, QProgressDialog &progress, QList<Page> &pages){
    std::unique_ptr<poppler::document> doc(poppler::document::load_from_file(path.toStdString()));
    if(!doc || doc->is_locked()) return;
    poppler::page_renderer renderer;
    renderer.set_image_format(poppler::image::format_argb32);
    progress.setMaximum(doc->pages());
    const QString base = QFileInfo(path).completeBaseName();
    for(int i = 0; i < doc->pages(); ++i){
        progress.setValue(i);
        if(progress.wasCanceled()) return;
        std::unique_ptr<poppler::page> page(doc->create_page(i));
        if(!page) continue;
        const auto raster = renderer.render_page(page.get());
        if(!raster.is_valid()) continue;
        QImage image(reinterpret_cast<const uchar *>(raster.const_data()), raster.width(),
                     raster.height(), raster.bytes_per_row(), QImage::Format_ARGB32);
        appendImage(pages, base + QString("-%1.png").arg(i + 1, 4, 10, QChar('0')), image.copy());
    }
}

void restorePreferences(const QDomElement &root, QList<Page> &pages){
    QHash<QString, QList<int>> indices;
    for(int i = 0; i < pages.size(); ++i) indices[pages[i].fileName()].append(i);
    for(auto node = root.firstChildElement("page"); !node.isNull(); node = node.nextSiblingElement("page")){
        auto &matches = indices[node.firstChildElement("src").text()];
        if(matches.isEmpty()) continue;
        Page &page = pages[matches.takeFirst()];
        page.setLevelHigh(qBound(0, node.attribute("levelHigh", "255").toInt(), 255));
        page.setLevelLow(qBound(0, node.attribute("levelLow").toInt(), page.levelHigh()));
        const double angle = node.attribute("rotate").toDouble();
        if(qIsFinite(angle)) page.setRotate(angle);
        const int w = node.attribute("cropWidth").toInt();
        const int h = node.attribute("cropHeight").toInt();
        const int x = node.attribute("cropX").toInt();
        const int y = node.attribute("cropY").toInt();
        if(w > 0 && h > 0 && qint64(w) * h <= qint64(page.image()->width()) * page.image()->height() * 4
           && qint64(x) + w <= INT_MAX && qint64(y) + h <= INT_MAX)
            page.setCropRect(QRect(x, y, w, h));
    }
}
}

void ePages::openFileOrDir(QString fileName){
    if(fileName.isEmpty()) return;
    QString source = fileName;
    QString project;
    QDomDocument doc;
    if(!QFileInfo(fileName).isDir() && fileName.endsWith(".xml", Qt::CaseInsensitive)){
        QFile file(fileName);
        if(!file.open(QIODevice::ReadOnly) || !doc.setContent(&file) ||
           doc.documentElement().tagName() != "ePages"){
            statusBar()->showMessage(tr("Invalid project: %1").arg(fileName));
            return;
        }
        source = doc.documentElement().firstChildElement("source").text();
        if(source.isEmpty()){
            statusBar()->showMessage(tr("Missing project source"));
            return;
        }
        source = QFileInfo(fileName).dir().absoluteFilePath(source);
        project = fileName;
    }

    // Keep the current document intact until the new pages have stable addresses.
    QList<Page> pages;
    QProgressDialog progress(source, tr("Cancel"), 0, 0, this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    progress.setAutoReset(false);
    const QFileInfo info(source);
    const QString suffix = info.suffix().toLower();
    if(info.isDir()) readDirectory(source, progress, pages);
    else if(info.isFile() && (suffix == "zip" || suffix == "cbz")) readArchive(source, progress, pages);
    else if(info.isFile() && suffix == "pdf") readPdf(source, progress, pages);
    if(progress.wasCanceled()) return;
    progress.hide();
    if(pages.isEmpty()){
        statusBar()->showMessage(tr("No readable pages: %1").arg(source));
        return;
    }
    if(!project.isEmpty()) restorePreferences(doc.documentElement(), pages);

    statusBar()->clearMessage();
    mpMainPage = nullptr;
    for(auto &page : mPages) delete page.pageLabel();
    mPages.swap(pages);
    mXmlFileName = project;
    mSourceName = info.absoluteFilePath();
    for(auto &page : mPages){
        auto *label = new PageLabel();
        label->setPixmap(QPixmap::fromImage(page.image()->scaledToWidth(qMax(1, ui->listWidget->width() * 4 / 5))));
        ui->listLayout->addWidget(label);
        page.setPageLabel(label);
        connect(label, &PageLabel::clicked, this, &ePages::changeMainLabel);
    }
    setMainLabel(mPages.first());
    fitToWindow();
    if(ui->actionAnalysis->isChecked()) mpAnalysisDialog->setPages(mPages);
    updateActions();
    updateWinodowTitle();
}

void ePages::openFileDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastOpenDir = settings.value("lastOpenDir", "~").toString();
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"), lastOpenDir, tr("Files (*.zip *.cbz *.xml *.pdf)"));
    if(fileName.isEmpty()) return;

    openFileOrDir(fileName);

    QFileInfo fileInfo(fileName);
    settings.setValue("lastOpenDir", fileInfo.absolutePath());
}

void ePages::openAnalysisDialog(){
    if(!mpMainPage) return;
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
        mpAnalysisDialog->setPages(mPages);
        mpAnalysisDialog->move(lastPos);
        mpAnalysisDialog->show();
        previewPagePreference();
    } else {
        mpAnalysisDialog->close();
    }

    updateActions();
}

void ePages::openInspectorDialog(){
    if(!mpMainPage) return;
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
    if(exportDir.isEmpty()) return;

    exportPagesAsJpg(exportDir);
    lastExportDir = QFileInfo(exportDir).absolutePath();
    settings.setValue("lastExportDir", lastExportDir);
}

void ePages::openExportToFileDialog(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    QString lastExportDir = settings.value("lastExportDir", "~").toString();

    const QString pdfFilter = tr("PDF (*.pdf)");
    QString selected = tr("Archives (*.zip *.cbz)");
    const QString filters = selected + ";;" + pdfFilter;
    QString exportFile = QFileDialog::getSaveFileName(this, tr("Export pages"), lastExportDir, filters, &selected);
    if(exportFile.isEmpty()) return;

    const QString suffix = QFileInfo(exportFile).suffix().toLower();
    if(suffix != "zip" && suffix != "cbz" && suffix != "pdf"){
        exportFile += selected == pdfFilter ? ".pdf" : ".zip";
        if(QFileInfo::exists(exportFile) && QMessageBox::question(this, tr("Overwrite file?"),
            tr("Replace %1?").arg(exportFile), QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
            return;
    }
    if(exportFile.endsWith(".pdf", Qt::CaseInsensitive)) exportPagesAsPdf(exportFile);
    else exportPagesAsZip(exportFile);

    lastExportDir = QFileInfo(exportFile).absolutePath();
    settings.setValue("lastExportDir", lastExportDir);
}

namespace {
QImage exportImage(const Page &page){
    const auto image = page.convertedImage();
    if(!image.hasAlphaChannel()) return image;
    QImage opaque(image.size(), QImage::Format_RGB32);
    opaque.fill(Qt::white);
    QPainter painter(&opaque);
    painter.drawImage(0, 0, image);
    return opaque;
}

// Archives can contain identically named pages from different subdirectories.
QString uniqueName(const QString &name, QSet<QString> &used){
    const QFileInfo info(name);
    QString result = name;
    for(int n = 2; used.contains(result.toCaseFolded()); ++n)
        result = info.completeBaseName() + "-" + QString::number(n) + "." + info.suffix();
    used.insert(result.toCaseFolded());
    return result;
}
}

void ePages::exportPagesAsJpg(QString dirName){
    QProgressDialog progress(tr("Export to %1").arg(dirName), tr("Cancel"), 0, mPages.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    QSet<QString> used;
    bool overwrite = false;
    for(int i = 0; i < mPages.size(); ++i){
        progress.setValue(i);
        if(progress.wasCanceled()) return;
        const auto &page = mPages[i];
        const QString path = QDir(dirName).filePath(uniqueName(page.fileName(), used));
        if(!overwrite && QFileInfo::exists(path)){
            if(QMessageBox::question(this, tr("Overwrite files?"),
                tr("Replace existing images with matching names in %1?").arg(dirName),
                QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
            overwrite = true;
        }
        QSaveFile file(path);
        const auto format = QFileInfo(path).suffix().toLatin1();
        if(!file.open(QIODevice::WriteOnly) || !exportImage(page).save(&file, format.constData()) || !file.commit()){
            QMessageBox::warning(this, tr("Export failed"), path);
            return;
        }
    }
}

void ePages::exportPagesAsZip(QString fileName){
    QSaveFile output(fileName);
    QuaZip zip(&output);
    zip.setAutoClose(false);
    zip.setFileNameCodec("UTF-8");
    if(!zip.open(QuaZip::mdCreate)){
        QMessageBox::warning(this, tr("Export failed"), fileName);
        return;
    }

    QProgressDialog progress(tr("Export to %1").arg(fileName), tr("Cancel"), 0, mPages.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    QSet<QString> used;
    const auto base = QFileInfo(fileName).completeBaseName();
    const QString prefix = base.isEmpty() || base == "." || base == ".." ? "pages/" : base + "/";
    bool ok = true;
    for(int i = 0; i < mPages.size(); ++i){
        progress.setValue(i);
        if(progress.wasCanceled()) break;
        const auto &page = mPages[i];
        const QString name = uniqueName(page.fileName(), used);
        QuaZipFile entry(&zip);
        if(!entry.open(QIODevice::WriteOnly, QuaZipNewInfo(prefix + name))){
            ok = false;
            break;
        }
        ok = exportImage(page).save(&entry, QFileInfo(name).suffix().toLatin1().constData());
        entry.close();
        if(entry.getZipError() != ZIP_OK) ok = false;
        if(!ok) break;
    }
    zip.close();
    if(progress.wasCanceled()) return;
    if(!ok || zip.getZipError() != ZIP_OK || !output.commit())
        QMessageBox::warning(this, tr("Export failed"), fileName);
}

void ePages::exportPagesAsPdf(QString fileName){
    QSaveFile output(fileName);
    if(!output.open(QIODevice::WriteOnly)){
        QMessageBox::warning(this, tr("Export failed"), output.errorString());
        return;
    }
    QProgressDialog progress(tr("Export to %1").arg(fileName), tr("Cancel"), 0, mPages.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    bool ok = false;
    {
        QPdfWriter pdf(&output);
        pdf.setResolution(72);
        QPainter painter;
        for(int i = 0; i < mPages.size(); ++i){
            progress.setValue(i);
            if(progress.wasCanceled()) return;
            const auto image = exportImage(mPages[i]);
            ok = !image.isNull() && pdf.setPageSize(QPageSize(image.size(), QString(), QPageSize::ExactMatch))
                && pdf.setPageMargins(QMarginsF()) && (i == 0 ? painter.begin(&pdf) : pdf.newPage());
            if(!ok) break;
            painter.drawImage(0, 0, image);
        }
        if(painter.isActive()) ok = painter.end() && ok;
    }
    if(!ok || !output.commit()) QMessageBox::warning(this, tr("Export failed"), fileName);
}

void ePages::save(){
    if(!saveXmlFile(mXmlFileName)) return;
    updateActions();
    updateWinodowTitle();
}

void ePages::saveAs(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");

    QString lastSaveDir = settings.value("lastSaveDir", "~").toString();
    QString xmlFileName = QFileDialog::getSaveFileName(this, tr("Save file"), lastSaveDir, tr("XML (*.xml)"));
    if(xmlFileName.isEmpty()) return;

    if(!saveXmlFile(xmlFileName)) return;
    mXmlFileName = xmlFileName;

    updateActions();
    updateWinodowTitle();

    QFileInfo fileInfo(mXmlFileName);
    settings.setValue("lastSaveDir", fileInfo.absolutePath());
}

bool ePages::saveXmlFile(QString fileName){
    QSaveFile file(fileName);
    if(!file.open(QIODevice::WriteOnly | QIODevice::Text)){
        QMessageBox::warning(this, tr("Save failed"), file.errorString());
        return false;
    }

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

    if(writer.hasError() || !file.commit()){
        QMessageBox::warning(this, tr("Save failed"), file.errorString());
        return false;
    }
    return true;
}

void ePages::dragEnterEvent(QDragEnterEvent *event){
    const auto urls = event->mimeData()->urls();
    if(!urls.isEmpty() && urls.first().isLocalFile()) event->acceptProposedAction();
    else event->ignore();
}

void ePages::dropEvent(QDropEvent *event){
    const auto urls = event->mimeData()->urls();
    if(urls.isEmpty() || !urls.first().isLocalFile()){
        event->ignore();
        return;
    }
    openFileOrDir(urls.first().toLocalFile());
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
    const bool editing = ui->actionAnalysis->isChecked();
    const QImage image = editing
        ? Page::convertImage(page.image(), page.levelHigh(), page.levelLow(), page.rotate(), QRect())
        : page.convertedImage();
    ui->mainGraphicsView->setPixmap(QPixmap::fromImage(image));
    ui->mainGraphicsView->setCropRectEnabled(editing && !page.cropRect().isEmpty());
    Page *previousMainPage = mpMainPage;
    mpMainPage =  &page;

    // update selected frame
    if(previousMainPage && previousMainPage->valid()){
        previousMainPage->pageLabel()->setFrameStyle(QFrame::NoFrame);
    }
    mpMainPage->pageLabel()->setFrameStyle(QFrame::Panel | QFrame::Plain);
    mpMainPage->pageLabel()->setLineWidth(3);
    ui->listScrollArea->ensureWidgetVisible(mpMainPage->pageLabel());

    if(editing){
        ui->mainGraphicsView->setCropRect(mpMainPage->cropRect());
        mpAnalysisDialog->setMainPage(*mpMainPage);
    }

    if(ui->actionInspector->isChecked()){
        mpInspectorDialog->setMainPage(*mpMainPage);
    }
}

void ePages::previewPagePreference(){
    if(!mpMainPage || mpAnalysisDialog == 0 || !mpAnalysisDialog->isVisible()) return;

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
    if(mpMainPage) setMainLabel(*mpMainPage);
}

void ePages::applyPagePreference(){
    auto apply = [this](Page &page){
        page.setLevelHigh(mpAnalysisDialog->levelHigh());
        page.setLevelLow(mpAnalysisDialog->levelLow());
        page.setRotate(mpAnalysisDialog->rotate());
        page.setCropRect(mpAnalysisDialog->cropRect());
    };
    apply(*mpMainPage);
    if(mpAnalysisDialog->applyToOtherFiles()){
        const int first = mpAnalysisDialog->fromIndex();
        const int last = mpAnalysisDialog->toIndex();
        const auto filter = mpAnalysisDialog->filterPage();
        if(first >= 0 && last < mPages.size()){
            for(int i = first; i <= last; ++i){
                const bool even = (i + 1) % 2 == 0;
                if(filter == All || even == (filter == Even)) apply(mPages[i]);
            }
        }
    }

    if(ui->actionInspector->isChecked()) mpInspectorDialog->setMainPage(*mpMainPage);
    if(!mXmlFileName.isEmpty()){
        setWindowTitle("ePages [" + mXmlFileName + "*]");
    }
}


void ePages::rejectPagePreference(){
    QSettings settings(QSettings::NativeFormat, QSettings::UserScope, "net.eshima", "ePages");
    settings.setValue("analysisDialogLastPosition", mpAnalysisDialog->pos());
    ui->actionAnalysis->setChecked(false);
    if(mpMainPage) setMainLabel(*mpMainPage);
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
    if(!mpMainPage) return;
    const QSize imageSize = ui->mainGraphicsView->imageSize();
    if(imageSize.isEmpty()) return;

    double scaleHorizontal = (double)ui->mainGraphicsView->width() / imageSize.width() * FIT_TO_WINDOW_MARGIN_FACTOR;
    double scaleVertical   = (double)ui->mainGraphicsView->height() / imageSize.height() * FIT_TO_WINDOW_MARGIN_FACTOR;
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
    const bool loaded = mpMainPage != nullptr;
    ui->actionSaveAs->setEnabled(loaded);
    ui->actionExportToFile->setEnabled(loaded);
    ui->actionExportToDir->setEnabled(loaded);
    ui->actionFitToWindow->setEnabled(loaded);
    ui->actionOneByOnePixelView->setEnabled(loaded);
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
