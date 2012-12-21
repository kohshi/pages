#ifndef LISTLABEL_H
#define LISTLABEL_H

#include <QLabel>

class QMouseEvent;
class QImage;

class ListLabel : public QLabel
{
    Q_OBJECT;
public:
    ListLabel(QWidget *parent = 0);

    void setImage(const QImage *image);
    const QImage *image()const;
signals:
    void clicked();

protected:
    virtual void mousePressEvent(QMouseEvent *event);

private:
    const QImage *mpImage;
    
};

inline void ListLabel::setImage(const QImage *image){
    mpImage = image;
}

inline const QImage *ListLabel::image()const{
    return mpImage;
}

#endif // LISTLABEL_H
