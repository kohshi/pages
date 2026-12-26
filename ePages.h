#ifndef EPAGES_H
#define EPAGES_H

#include <QMainWindow>

#include <QList>
#include <QImage>
#include <QString>

#include "Page.h"

class AnalysisDialog;
class InspectorDialog;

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

    virtual bool eventFilter(QObject *obj, QEvent *event);
    
private slots:
    // File
    void openFileDialog();
    void openExportToDirDialog();
    void openExportToFileDialog();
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

    void updateCropRect();

private:
    friend class DocumentTest;
    void openFileOrDir(QString fileName);
    void exportPagesAsJpg(QString dirName);
    void exportPagesAsZip(QString fileName);
    void exportPagesAsPdf(QString fileName);

    bool saveXmlFile(QString fileName);

    void updateActions();
    void updateWinodowTitle();

    void setMainLabel(Page &page);

    Ui::ePages *ui;

    QList<Page>       mPages;
    Page             *mpMainPage;

    QString mSourceName;
    QString mXmlFileName;

    AnalysisDialog *mpAnalysisDialog;
    InspectorDialog *mpInspectorDialog;

    static const double FIT_TO_WINDOW_MARGIN_FACTOR;
};

#endif // EPAGES_H
