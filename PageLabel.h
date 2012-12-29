#ifndef PAGELABEL_H
#define PAGELABEL_H

#include <QLabel>

class QMouseEvent;
class QImage;

class PageLabel : public QLabel
{
    Q_OBJECT;
public:
    PageLabel(QWidget *parent = 0);

    void setImage(const QImage *image);
    const QImage *image()const;

signals:
    void clicked();

protected:
    virtual void mousePressEvent(QMouseEvent *event);

private:
    const QImage *mpImage;
    
};

inline void PageLabel::setImage(const QImage *image){
    mpImage = image;
}

inline const QImage *PageLabel::image()const{
    return mpImage;
}

#endif // PAGELABEL_H
