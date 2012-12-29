#include "PageLabel.h"

#include <QMouseEvent>
#include <QPalette>

PageLabel::PageLabel(QWidget *parent) :
    QLabel(parent)
{
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    QPalette palette;
    palette.setColor(QPalette::Foreground, Qt::darkCyan);
    setPalette(palette);
}

void PageLabel::mousePressEvent(QMouseEvent *event){
    emit clicked();
}
