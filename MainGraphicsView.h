#ifndef MAINGRAPHICSVIEW_H
#define MAINGRAPHICSVIEW_H

#include <QGraphicsView>

class MainGraphicsView : public QGraphicsView
{
public:
    MainGraphicsView(QWidget * parent = 0);

    double currentScale()const;

    virtual bool event(QEvent *event);

protected:
    virtual void dragEnterEvent(QDragEnterEvent *event);
    virtual void dropEvent(QDropEvent *event);

    virtual void mousePressEvent(QMouseEvent* event);
    virtual void mouseReleaseEvent(QMouseEvent *event);
    virtual void mouseMoveEvent(QMouseEvent *event);
    virtual void wheelEvent(QWheelEvent *event);

    virtual void keyPressEvent(QKeyEvent *event);
    virtual void keyReleaseEvent(QKeyEvent *event);

    virtual void resizeEvent(QResizeEvent *event);

private:
    void SetCenter(const QPointF& centerPoint);
    QPointF GetCenter()const;

private:
    //Holds the current centerpoint for the view, used for panning and zooming
    QPointF mCurrentCenterPoint;
    //From panning the view
    QPoint mLastPanPoint;
};

inline QPointF MainGraphicsView::GetCenter()const{
    return mCurrentCenterPoint;
}

#endif // MAINGRAPHICSVIEW_H
