#include "ListLabel.h"

#include <QMouseEvent>

ListLabel::ListLabel(QWidget *parent) :
    QLabel(parent)
{
}

void ListLabel::mousePressEvent(QMouseEvent *event){
    emit clicked();
}
