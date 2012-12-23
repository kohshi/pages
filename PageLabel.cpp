#include "PageLabel.h"

#include <QMouseEvent>

PageLabel::PageLabel(QWidget *parent) :
    QLabel(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void PageLabel::mousePressEvent(QMouseEvent *event){
    emit clicked();
}
