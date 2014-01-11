#ifndef EPAGES_H
#define EPAGES_H

#include <QMainWindow>

#include <QList>
#include <QImage>
#include <QString>

#include "Page.h"

class PageLabel;
class AnalysisDialog;
class InspectorDialog;
class QGraphicsScene;
class QGraphicsPixmapItem;

namespace Ui {
class ePages;
}

class ePages : public QMainWindow
{
    Q_OBJECT
    
public:
    explicit ePages(QWidget *parent = 0);
    ~ePages();


protected:
    virtual void dragEnterEvent(QDragEnterEvent *event);
    virtual void dropEvent(QDropEvent *event);

    virtual void keyPressEvent(QKeyEvent *event);

    virtual void closeEvent(QCloseEvent *event);
    
private slots:
    // File
    void openFileDialog();
    void openExportDirDialog();
    void openExportFileDialog();
    void save();
    void saveAs();

    // Edit
    void openAnalysisDialog();
    void openInspectorDialog();

    void changeMainLabel();
    void previewPagePreference();

    void acceptPagePreference();
    void applyPagePreference();
    void rejectPagePreference();

    void closeInspectorDialog();

    // View
    void oneByOnePixelView();
    void fitToWindow();

private:
    void openFile(QString fileName);
    void openXmlFile(QString fileName);
    void openZipFile(QString fileName);
    void openDir(QString dirName);

    void exportPagesAsJpg(QString dirName);
    void exportPagesAsZip(QString fileName);

    void saveXmlFile(QString fileName);

    void updateActions();
    void updateWinodowTitle();

    void setMainLabel(Page &page);

    QImage convertImage(const QImage *image, int high, int low);

private:
    Ui::ePages *ui;
    QGraphicsScene *mpMainScene;
    QGraphicsPixmapItem *mpMainPixmapItem;

    QList<Page>       mPages;
    QList<PageLabel*> mPageLabels;
    Page             *mpMainPage;

    QString mSourceName;
    QString mXmlFileName;

    AnalysisDialog *mpAnalysisDialog;
    InspectorDialog *mpInspectorDialog;

    static const double FIT_TO_WINDOW_MARGIN_FACTOR;
};

#endif // EPAGES_H
