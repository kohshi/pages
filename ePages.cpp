#include "ePages.h"
#include "ui_ePages.h"

#include <quazip/unzip.h>
#include <quazip/quazip.h>
#include <quazip/quazipfile.h>
#include <quazip/quazipfileinfo.h>

#include "ListLabel.h"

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

#include <QDebug>

ePages::ePages(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::ePages)
{
    ui->setupUi(this);
    ui->menuBar->setEnabled(true);
    ui->menuBar->setVisible(true);
    connect(ui->actionOpen, SIGNAL(triggered()), this, SLOT(openFile()));

    setAcceptDrops(true);
}

ePages::~ePages()
{
    delete ui;
}

void ePages::openFile(QString fileName){

    QuaZip zipFile(fileName);
    zipFile.open(QuaZip::mdUnzip);
    if(!zipFile.isOpen()) return;

    QuaZipFile file(&zipFile);

    QVBoxLayout *listLayout = new QVBoxLayout();
    ui->ListWidget->setLayout(listLayout);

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
        if(fileInfo.isDir() || QString::compare(fileInfo.suffix(), "jpg", Qt::CaseInsensitive)){
            file.close();
            progressDialog.setValue(i);
            if(progressDialog.wasCanceled()){
                break;
            }
            continue;
        }

        QByteArray data = file.readAll();
        QImage image = QImage::fromData(data);

        QPixmap pixmap = QPixmap::fromImage(image);
        if(isFirstPicture){
            ui->MainLabel->setPixmap(pixmap.scaled(ui->MainLabel->size(), Qt::KeepAspectRatio));
            isFirstPicture = false;
        }

        ListLabel *label = new ListLabel(this);
        label->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        double aspect = (double)pixmap.width() / pixmap.height();
        const double listAreaWidth = 150.0;
        label->setPixmap(pixmap.scaled(QSize(listAreaWidth, (int)(listAreaWidth/aspect)), Qt::KeepAspectRatio));

        listLayout->addWidget(label);
        ui->ListWidget->adjustSize();

        mListLabels.push_back(label);
        mListImages.push_back(image);

        label->setImage(&mListImages.back());

        connect(label, SIGNAL(clicked()), this, SLOT(changeMainLabel()));

        file.close();
        progressDialog.setValue(i);
        if(progressDialog.wasCanceled()){
            break;
        }
    }
    zipFile.close();
}

void ePages::openFileDialog(){
    QString fileName = QFileDialog::getOpenFileName(this, tr("Open File"),".",tr("File (*.zip)"));
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if(suffix=="zip"){
        openFile(fileName);
    }
}

void ePages::dragEnterEvent(QDragEnterEvent *event){
    event->accept();
}

void ePages::dropEvent(QDropEvent *event){
    QUrl url = event->mimeData()->urls()[0];
    QString fileName = url.toLocalFile();
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if(suffix=="zip"){
        event->acceptProposedAction();
        openFile(fileName);
    }
}

void ePages::changeMainLabel(){
    ListLabel *label = qobject_cast<ListLabel*>(sender());
    QPixmap pixmap = QPixmap::fromImage(*(label->image()));
    ui->MainLabel->setPixmap(pixmap.scaled(ui->MainLabel->size(), Qt::KeepAspectRatio));
}
