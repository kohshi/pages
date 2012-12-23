#ifndef MAINGRAPHICSVIEW_H
#define MAINGRAPHICSVIEW_H

#include <QGraphicsView>

class MainGraphicsView : public QGraphicsView
{
public:
    MainGraphicsView(QWidget * parent = 0);

protected:
    virtual void dragEnterEvent(QDragEnterEvent *event);
    virtual void dropEvent(QDropEvent *event);
};

#endif // MAINGRAPHICSVIEW_H
