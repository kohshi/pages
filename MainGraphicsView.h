#ifndef MAINGRAPHICSVIEW_H
#define MAINGRAPHICSVIEW_H

#include <QGraphicsView>

class QGraphicsRectItem;

class MainGraphicsView : public QGraphicsView
{
    Q_OBJECT

public:
    MainGraphicsView(QWidget * parent = 0);

    void setPixmap(const QPixmap &pixmap);
    void setCropRectEnabled(bool enabled);
    void setCropRect(QRectF cropRect);

    QSize imageSize() const;
    double currentScale()const;
    QRectF cropRect()const;

    virtual bool event(QEvent *event);

signals:
    void cropRectChanged();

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

    virtual void focusInEvent(QFocusEvent *event);
    virtual void focusOutEvent(QFocusEvent *event);

private:
    void SetCenter(const QPointF& centerPoint);
    QPointF GetCenter()const;

private:
    QGraphicsScene *mpMainScene;
    QGraphicsPixmapItem *mpMainPixmapItem;
    //Holds the current centerpoint for the view, used for panning and zooming
    QPointF mCurrentCenterPoint;
    //From panning the view
    QPoint mLastPanPoint;

    QPointF mMargin;
    QGraphicsRectItem *mpCropRectItem;
    QRectF mCropRect;
    bool mIsCropRectDragged;
    bool mIsCropRectEnabled = false;
};

inline QPointF MainGraphicsView::GetCenter()const{
    return mCurrentCenterPoint;
}

inline QRectF MainGraphicsView::cropRect()const{
    return mCropRect;
}

#endif // MAINGRAPHICSVIEW_H
