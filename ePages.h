#ifndef EPAGES_H
#define EPAGES_H

#include <QMainWindow>

#include <QList>
#include <QImage>
#include <QString>

#include "Page.h"

class PageLabel;
class AnalysisDialog;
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

    virtual void closeEvent(QCloseEvent *);
    
private slots:
    void openFileDialog();
    void openAnalysisDialog();
    void exportFiles();

    void changeMainLabel();
    void updateMainLabel();

    void acceptPagePreference();
    void rejectPagePreference();

private:
    void openFile(QString fileName);

    QImage convertImage(const QImage *image, int high, int low);

private:
    Ui::ePages *ui;
    QGraphicsScene *mpMainScene;
    QGraphicsPixmapItem *mpMainPixmapItem;

    QList<Page>       mPages;
    QList<PageLabel*> mPageLabels;
    Page             *mpMainPage;

    AnalysisDialog *mpAnalysisDialog;

    static const double LIST_AREA_WIDTH;
};

#endif // EPAGES_H
