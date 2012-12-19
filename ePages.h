#ifndef EPAGES_H
#define EPAGES_H

#include <QMainWindow>

#include <QList>
#include <QImage>
#include <QString>

class ListLabel;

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
    
private slots:
    void openFileDialog();
    void changeMainLabel();

private:
    void openFile(QString fileName);

private:
    Ui::ePages *ui;

    QList<ListLabel*> mListLabels;
    QList<QImage>     mListImages;
};

#endif // EPAGES_H
