#include "PageLabel.h"

#include <QMouseEvent>

PageLabel::PageLabel(QWidget *parent) :
    QLabel(parent)
{
}

void PageLabel::mousePressEvent(QMouseEvent *event){
    emit clicked();
}
