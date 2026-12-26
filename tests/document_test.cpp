#include <QtTest>
#include <QMimeData>
#include <QProgressDialog>
#include <QTemporaryDir>
#include "ePages.h"
#include "ui_ePages.h"
#include "AnalysisDialog.h"

class DocumentTest : public QObject {
    Q_OBJECT
private slots:
    void invalidInput(){
        ePages window;
        QVERIFY(!window.ui->actionFitToWindow->isEnabled());
        window.fitToWindow();
        QMimeData text;
        text.setText("not a file");
        QDropEvent drop({}, Qt::CopyAction, &text, Qt::LeftButton, Qt::NoModifier);
        window.dropEvent(&drop);
        QVERIFY(!drop.isAccepted());

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QImage image(64, 32, QImage::Format_RGB32);
        image.fill(Qt::green);
        QVERIFY(image.save(dir.filePath("valid.png")));
        QFile bad(dir.filePath("bad.png"));
        QVERIFY(bad.open(QIODevice::WriteOnly));
        bad.close();
        window.openFileOrDir(dir.path());
        QCOMPARE(window.mPages.size(), 1);
        QVERIFY(window.ui->actionFitToWindow->isEnabled());
        Page *selected = window.mpMainPage;
        QFile project(dir.filePath("self.xml"));
        QVERIFY(project.open(QIODevice::WriteOnly));
        project.write("<ePages><source>self.xml</source></ePages>");
        project.close();
        window.openFileOrDir(project.fileName());
        window.openFileOrDir(bad.fileName());
        QTemporaryDir empty;
        window.openFileOrDir(empty.path());
        QCOMPARE(window.mpMainPage, selected);
        QCOMPARE(window.mXmlFileName, QString());
    }

    void canceledExport(){
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QImage image(64, 64, QImage::Format_RGB32);
        image.fill(Qt::red);
        for(int i = 0; i < 10; ++i)
            QVERIFY(image.save(dir.filePath(QString::number(i) + ".png")));
        ePages window;
        window.openFileOrDir(dir.path());
        QFile original(dir.filePath("existing.zip"));
        QVERIFY(original.open(QIODevice::WriteOnly));
        original.write("original");
        original.close();
        bool canceled = false;
        QTimer::singleShot(0, &window, [&]{
            if(auto *progress = window.findChild<QProgressDialog *>()){
                progress->cancel();
                canceled = true;
            }
        });
        window.exportPagesAsZip(original.fileName());
        QVERIFY(canceled);
        QVERIFY(original.open(QIODevice::ReadOnly));
        QCOMPARE(original.readAll(), QByteArray("original"));
    }

    void roundTrip(){
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QImage image(120, 96, QImage::Format_ARGB32);
        image.fill(QColor(17, 43, 91));
        for(int i = 0; i < 20; ++i)
            QVERIFY(image.save(dir.filePath(QString("%1.png").arg(i))));
        ePages window;
        window.openFileOrDir(dir.path());
        QCOMPARE(window.mPages.size(), 20);
        const auto archive = dir.filePath("pages.cbz");
        window.exportPagesAsZip(archive);
        QVERIFY(QFileInfo::exists(archive));
        window.openFileOrDir(archive);
        QCOMPARE(window.mSourceName, archive);
        QCOMPARE(window.mPages.size(), 20);
        QCOMPARE(window.mpMainPage, &window.mPages.first());
        QCOMPARE(window.mpMainPage->image()->pixelColor(0, 0), QColor(17, 43, 91));

        const auto project = dir.filePath("pages.xml");
        window.mpMainPage->setCropRect(QRect(2, 2, 80, 64));
        window.mpMainPage->setRotate(1.5);
        QVERIFY(window.saveXmlFile(project));
        window.openFileOrDir(project);
        QCOMPARE(window.mXmlFileName, project);
        QCOMPARE(window.ui->mainGraphicsView->imageSize(), QSize(80, 64));
        window.ui->actionAnalysis->trigger();
        QCOMPARE(window.mpAnalysisDialog->rotate(), 1.5);
        window.setMainLabel(window.mPages[1]);
        QCOMPARE(window.mpAnalysisDialog->rotate(), 0.);
        window.setMainLabel(window.mPages[0]);
        QCOMPARE(window.mpAnalysisDialog->rotate(), 1.5);
        window.ui->actionAnalysis->trigger();
        QCOMPARE(window.ui->mainGraphicsView->imageSize(), QSize(80, 64));

        const auto pdf = dir.filePath("pages.pdf");
        window.exportPagesAsPdf(pdf);
        window.openFileOrDir(pdf);
        QCOMPARE(window.mSourceName, pdf);
        QCOMPARE(window.mPages.size(), 20);
        QCOMPARE(window.mPages[0].image()->size(), QSize(80, 64));
        QCOMPARE(window.mPages[1].image()->size(), image.size());
    }
};

QTEST_MAIN(DocumentTest)
#include "document_test.moc"
