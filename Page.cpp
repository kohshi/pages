#include <QTransform>

#include "Page.h"
#include "PageLabel.h"


Page::Page()
{
    mLevelHigh = 255;
    mLevelLow = 0;
    mRotate = 0.0;
    mCropRect = QRect();
}

Page::~Page()
{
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

QImage Page::convertedImage()const{
    return convertImage(&mImage, mLevelHigh, mLevelLow, mRotate, mCropRect);
}

const PageLabel *Page::pageLabel()const{
    return mpPageLabel;
}

PageLabel *Page::pageLabel(){
    return mpPageLabel;
}

QImage Page::convertImage(const QImage *srcImage, int high, int low, double rotate, QRect cropRect){

    if(high == 255 && low == 0){
        const QImage rotated = rotate == 0.0 ? *srcImage :
            srcImage->transformed(QTransform().rotate(rotate), Qt::SmoothTransformation);
        return cropRect.isEmpty() ? rotated : rotated.copy(cropRect);
    }

    QImage image(srcImage->size(), QImage::Format_RGB32);

    for(int j = 0; j < image.height(); j++){
        for(int i = 0; i < image.width(); i++){
            QRgb rgb = srcImage->pixel(i, j);
            double y =  0.299 * qRed(rgb) + 0.587 * qGreen(rgb) + 0.114 * qBlue(rgb);
            double u = -0.169 * qRed(rgb) - 0.331 * qGreen(rgb) + 0.500 * qBlue(rgb);
            double v =  0.500 * qRed(rgb) - 0.419 * qGreen(rgb) - 0.081 * qBlue(rgb);

            if(y < low){
                y = 0.0;
            } else if (high <= y){
                y = 255.0;
            } else {
                y = 255.0 * y / (double)(high - low) - 255.0 * low / (double)(high - low);
            }

            int r = qBound(0, (int)(1.000 * y             + 1.402 * v + 0.5), 255);
            int g = qBound(0, (int)(1.000 * y - 0.344 * u - 0.714 * v      ), 255);
            int b = qBound(0, (int)(1.000 * y + 1.772 * u                  ), 255);
            image.setPixel(i, j, qRgb(r, g, b));
        }
    }

    QImage rotatedImage = image.transformed(QTransform().rotate(rotate), Qt::SmoothTransformation);
    if(cropRect.isEmpty()){
        return rotatedImage;
    }
    else{
        return rotatedImage.copy(cropRect);
    }
}
