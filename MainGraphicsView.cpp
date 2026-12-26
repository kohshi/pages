#include "MainGraphicsView.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QToolTip>
#include <QPalette>
#include <QGraphicsRectItem>

#include <QSwipeGesture>
#include <QPanGesture>
#include <QPinchGesture>

#include <QDebug>

MainGraphicsView::MainGraphicsView(QWidget * parent) : QGraphicsView(parent)
{
    grabGesture(Qt::PanGesture);
    grabGesture(Qt::PinchGesture);
    grabGesture(Qt::SwipeGesture);

    mpMainScene = new QGraphicsScene(this);
    mpMainPixmapItem = new QGraphicsPixmapItem();
    mpMainScene->addItem(mpMainPixmapItem);
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setScene(mpMainScene);

    mMargin = QPointF(50, 50);

    // Overlay
    mpCropRectItem = new QGraphicsRectItem(mpMainPixmapItem);
    mpCropRectItem->setPen(QPen(QBrush(Qt::red), 4., Qt::DashLine));
    mIsCropRectDragged = false;
}


void MainGraphicsView::dragEnterEvent(QDragEnterEvent *event){
    event->ignore();
}

void MainGraphicsView::dropEvent(QDropEvent *event){
    event->ignore();
}

void MainGraphicsView::wheelEvent(QWheelEvent* event) {

    if(!(event->modifiers() & Qt::ControlModifier)){
        //Get the position of the mouse before scaling, in scene coords
        QPointF pointBeforeScroll(mapToScene(event->position().toPoint()));

        QGraphicsView::wheelEvent(event);// scroll

        //Get the position after scaling, in scene coords
        QPointF pointAfterScroll(mapToScene(event->position().toPoint()));

        //Get the offset of how the screen moved
        QPointF offset = pointBeforeScroll - pointAfterScroll;

        mCurrentCenterPoint -= offset;
        return;
    }

    //Get the position of the mouse before scaling, in scene coords
    QPointF pointBeforeScale(mapToScene(event->position().toPoint()));

    //Get the original screen centerpoint
    QPointF screenCenter = GetCenter(); //mCurrentCenterPoint; //(visRect.center());

    //Scale the view ie. do the zoom
    double scaleFactor = 1.05; //How fast we zoom
    if(event->angleDelta().y() > 0) {
        //Zoom in
        scale(scaleFactor, scaleFactor);
    } else {
        //Zooming out
        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
    }

    //Get the position after scaling, in scene coords
    QPointF pointAfterScale(mapToScene(event->position().toPoint()));

    //Get the offset of how the screen moved
    QPointF offset = pointBeforeScale - pointAfterScale;

    //Adjust to the new center for correct zooming
    QPointF newCenter = screenCenter + offset;
    SetCenter(newCenter);

    QToolTip::showText(mapToGlobal(event->position().toPoint()), QString::number(currentScale()*100.0, 'f', 1) + "%");
}


/**
  * http://www.qtcentre.org/wiki/index.php?title=QGraphicsView:_Smooth_Panning_and_Zooming
  * Sets the current centerpoint.  Also updates the scene's center point.
  * Unlike centerOn, which has no way of getting the floating point center
  * back, SetCenter() stores the center point.  It also handles the special
  * sidebar case.  This function will claim the centerPoint to sceneRec ie.
  * the centerPoint must be within the sceneRec.
  */
//Set the current centerpoint in the
void MainGraphicsView::SetCenter(const QPointF& centerPoint){
    //Get the rectangle of the visible area in scene coords
    QRectF visibleArea = mapToScene(rect()).boundingRect();

    //Get the scene area
    QRectF sceneBounds = sceneRect();

    double boundX = visibleArea.width() / 2.0 - mMargin.x();
    double boundY = visibleArea.height() / 2.0 - mMargin.y();
    double boundWidth = sceneBounds.width() - 2.0 * boundX;
    double boundHeight = sceneBounds.height() - 2.0 * boundY;

    //The max boundary that the centerPoint can be to
    QRectF bounds(boundX, boundY, boundWidth, boundHeight);

    if(bounds.contains(centerPoint)) {
        //We are within the bounds
        mCurrentCenterPoint = centerPoint;
    } else {
        //We need to clamp or use the center of the screen
        if(visibleArea.contains(sceneBounds)) {
            //Use the center of scene ie. we can see the whole scene
            mCurrentCenterPoint = sceneBounds.center();
        } else {

            mCurrentCenterPoint = centerPoint;

            //We need to clamp the center. The centerPoint is too large
            if(centerPoint.x() > bounds.x() + bounds.width()) {
                mCurrentCenterPoint.setX(bounds.x() + bounds.width());
            } else if(centerPoint.x() < bounds.x()) {
                mCurrentCenterPoint.setX(bounds.x());
            }

            if(centerPoint.y() > bounds.y() + bounds.height()) {
                mCurrentCenterPoint.setY(bounds.y() + bounds.height());
            } else if(centerPoint.y() < bounds.y()) {
                mCurrentCenterPoint.setY(bounds.y());
            }

        }
    }

    //Update the scrollbars
    centerOn(mCurrentCenterPoint);
}

/**
  * Handles when the mouse button is pressed
  */
void MainGraphicsView::mousePressEvent(QMouseEvent* event) {
    //For panning the view
    if(event->modifiers() & Qt::ControlModifier){
        mLastPanPoint = event->pos();
        setCursor(Qt::ClosedHandCursor);
    }
    else{
        if(mIsCropRectEnabled){
            QPointF posScene = mapToScene(event->pos());
            // When not manipulate crop rect mode, reset crop rect.
            if(cursor().shape() == Qt::CrossCursor){
                mCropRect = QRectF(posScene, posScene);
                mpCropRectItem->setRect(mCropRect);
                setCursor(Qt::SizeFDiagCursor);
            }
            mIsCropRectDragged = true;
        }
        else{
            setCursor(Qt::ArrowCursor);
        }
    }
    event->ignore();
}

/**
  * Handles when the mouse button is released
  */
void MainGraphicsView::mouseReleaseEvent(QMouseEvent* event) {
    if(event->modifiers() & Qt::ControlModifier){
        setCursor(Qt::OpenHandCursor);
        mLastPanPoint = QPoint();
    }
    else{
        if(mIsCropRectEnabled){
            mIsCropRectDragged = false;
            setCursor(Qt::CrossCursor);
        }
        else{
            setCursor(Qt::ArrowCursor);
        }
    }
    event->ignore();
}

/**
*Handles the mouse move event
*/
void MainGraphicsView::mouseMoveEvent(QMouseEvent* event) {
    if(event->modifiers() & Qt::ControlModifier){
        if(!mLastPanPoint.isNull()) {
            //Get how much we panned
            QPointF delta = mapToScene(mLastPanPoint) - mapToScene(event->pos());
            mLastPanPoint = event->pos();

            //Update the center ie. do the pan
            SetCenter(GetCenter() + delta);
        }
    }
    else{
        if(mIsCropRectEnabled){
            QPoint posScene = mapToScene(event->pos()).toPoint();
            QPoint tl = mCropRect.topLeft().toPoint();
            QPoint br = mCropRect.bottomRight().toPoint();
            if(mIsCropRectDragged){
                QPointF posScene = mapToScene(event->pos());
                bool isLeft = abs(posScene.x() - tl.x()) < abs(posScene.x() - br.x());
                bool isTop  = abs(posScene.y() - tl.y()) < abs(posScene.y() - br.y());

                switch(cursor().shape()){
                case Qt::SizeFDiagCursor:
                    isTop ? mCropRect.setTopLeft(posScene) : mCropRect.setBottomRight(posScene);
                    break;
                case Qt::SizeBDiagCursor:
                    isTop ? mCropRect.setTopRight(posScene) : mCropRect.setBottomLeft(posScene);
                    break;
                case Qt::SizeHorCursor:
                    isLeft ? mCropRect.setLeft(posScene.x()) : mCropRect.setRight(posScene.x());
                    break;
                case Qt::SizeVerCursor:
                    isTop ? mCropRect.setTop(posScene.y()) : mCropRect.setBottom(posScene.y());
                    break;
                }
                mpCropRectItem->setRect(mCropRect);
                emit cropRectChanged();
            }
            else{
                const QPoint margin(10, 10);
                QRect marginRect(mCropRect.topLeft().toPoint() - margin, mCropRect.bottomRight().toPoint() + margin);
                if(marginRect.contains(posScene)){
                    bool isLeft = abs(posScene.x() - tl.x()) < margin.x();
                    bool isTop  = abs(posScene.y() - tl.y()) < margin.y();
                    bool isRight= abs(posScene.x() - br.x()) < margin.x();
                    bool isBottom= abs(posScene.y() - br.y()) < margin.y();
                    if((isLeft && isTop) || (isRight && isBottom)){
                        setCursor(Qt::SizeFDiagCursor);
                    }
                    else if((isRight && isTop) || (isLeft && isBottom)){
                        setCursor(Qt::SizeBDiagCursor);
                    }
                    else if(isLeft || isRight){
                        setCursor(Qt::SizeHorCursor);
                    }
                    else if(isTop || isBottom){
                        setCursor(Qt::SizeVerCursor);
                    }
                    else setCursor(Qt::CrossCursor);
                }
                else setCursor(Qt::CrossCursor);
            }
        }
    }
    event->ignore();
}

/**
  * Need to update the center so there is no jolt in the
  * interaction after resizing the widget.
  */
void MainGraphicsView::resizeEvent(QResizeEvent* event){
    //Get the rectangle of the visible area in scene coords
    QRectF visibleArea = mapToScene(rect()).boundingRect();
    SetCenter(visibleArea.center());

    //Call the subclass resize so the scrollbars are updated correctly
    QGraphicsView::resizeEvent(event);
}

void MainGraphicsView::focusInEvent(QFocusEvent *event){
    mIsCropRectEnabled ? setCursor(Qt::CrossCursor) : setCursor(Qt::ArrowCursor);
    QGraphicsView::focusInEvent(event);
}

void MainGraphicsView::focusOutEvent(QFocusEvent *event){
    mIsCropRectDragged = false;
    setCursor(Qt::ArrowCursor);
    QGraphicsView::focusOutEvent(event);
}

double MainGraphicsView::currentScale()const{
    return transform().m11();//m11(Horizontal scale) as representative scale.
}

void MainGraphicsView::keyPressEvent(QKeyEvent *event){
    switch(event->key()){
    case Qt::Key_Control:
        setCursor(Qt::OpenHandCursor);
        break;
    }
    event->ignore();
}

void MainGraphicsView::keyReleaseEvent(QKeyEvent *event){
    switch(event->key()){
    case Qt::Key_Control:
        setCursor(Qt::ArrowCursor);
        break;
    }
    event->ignore();
}

bool MainGraphicsView::event(QEvent *event){
    if (event->type() == QEvent::Gesture){

        QGestureEvent *gestureEvent = static_cast<QGestureEvent*>(event);
        if (QGesture *gesture = gestureEvent->gesture(Qt::SwipeGesture)){
            //qDebug() << "Swipe Gesture";
            QSwipeGesture *swipe = static_cast<QSwipeGesture*>(gesture);
        }
        else if (QGesture *gesture = gestureEvent->gesture(Qt::PanGesture)){
            //qDebug() << "Pan Gesture";
             //panTriggered(static_cast<QPanGesture *>(pan));
        }
        else if (QGesture *gesture = gestureEvent->gesture(Qt::PinchGesture)){
            //qDebug() << "Pinch Gesture";
            {
                QPinchGesture *pinch = static_cast<QPinchGesture*>(gesture);

                QPinchGesture::ChangeFlags changeFlags = pinch->changeFlags();
                if (changeFlags & QPinchGesture::ScaleFactorChanged) {
                    QPoint pos = pinch->centerPoint().toPoint();
                    //Get the position of the mouse before scaling, in scene coords
                    QPointF pointBeforeScale(mapToScene(pos));

                    //Get the original screen centerpoint
                    QPointF screenCenter = GetCenter(); //mCurrentCenterPoint; //(visRect.center());

                    //Scale the view ie. do the zoom
                    double scaleFactor = 1.025; //How fast we zoom
                    //qDebug() << "my scaleFactor" << scaleFactor;
                    if(pinch->scaleFactor() > 1.0) {
                        //Zoom in
                        scale(scaleFactor, scaleFactor);
                    } else {
                        //Zooming out
                        scale(1.0 / scaleFactor, 1.0 / scaleFactor);
                    }

                    //Get the position after scaling, in scene coords
                    QPointF pointAfterScale(mapToScene(pos));

                    //Get the offset of how the screen moved
                    QPointF offset = pointBeforeScale - pointAfterScale;

                    //Adjust to the new center for correct zooming
                    QPointF newCenter = screenCenter + offset;
                    SetCenter(newCenter);

                    //QToolTip::showText(mapToGlobal(.toPoint()), QString::number(currentScale()*100.0, 'f', 1) + "%");
                }
            }
        }
    }

    return QGraphicsView::event(event);
}

QSize MainGraphicsView::imageSize() const{
    return mpMainPixmapItem->pixmap().size();
}

void MainGraphicsView::setPixmap(const QPixmap &pixmap){
    mpMainPixmapItem->setPixmap(pixmap);
    setSceneRect(QRectF(-mMargin, QSize(pixmap.width() + mMargin.x(), pixmap.height() + mMargin.y())));
}

void MainGraphicsView::setCropRect(QRectF cropRect){
    mCropRect = cropRect;
    mpCropRectItem->setVisible(mIsCropRectEnabled);
    mpCropRectItem->setRect(mCropRect);
}

void MainGraphicsView::setCropRectEnabled(bool enabled){
    mpCropRectItem->setVisible(enabled);
    mpCropRectItem->setRect(mCropRect);
    mIsCropRectEnabled = enabled;
    if(enabled){
        setCursor(Qt::CrossCursor);
    }
    else{
        setCursor(Qt::ArrowCursor);
    }
}
