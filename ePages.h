#ifndef EPAGES_H
#define EPAGES_H

#include <QMainWindow>

#include <QList>
#include <QImage>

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
    virtual void mousePressEvent(QMouseEvent *event);
    
private slots:
    void openFile();

    void changeMainLabel();

private:
    Ui::ePages *ui;

    QList<ListLabel*> mListLabels;
    QList<QImage>     mListImages;
};

#endif // EPAGES_H
