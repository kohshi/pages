#include "MainGraphicsView.h"

#include <QDragEnterEvent>
#include <QDropEvent>

MainGraphicsView::MainGraphicsView(QWidget * parent) : QGraphicsView(parent)
{
}


void MainGraphicsView::dragEnterEvent(QDragEnterEvent *event){
    event->ignore();
}

void MainGraphicsView::dropEvent(QDropEvent *event){
    event->ignore();
}
