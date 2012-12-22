#include "Page.h"
#include "PageLabel.h"

Page::Page()
{
    mLevelHigh = 255;
    mLevelLow = 0;
}

void Page::setImage(QImage image){
    mImage = image;
}

void Page::setPageLabel(PageLabel *pageLabel){
    mpPageLabel = pageLabel;
}

const QImage *Page::image()const{
    return &mImage;
}

const PageLabel *Page::pageLabel()const{
    return mpPageLabel;
}

PageLabel *Page::pageLabel(){
    return mpPageLabel;
}
