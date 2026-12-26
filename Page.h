#ifndef PAGE_H
#define PAGE_H

#include <QString>
#include <QImage>
//#include <QMatrix>

class PageLabel;

class Page
{
public:
    Page();
    ~Page();

    void setLevelHigh(int levelHigh);
    void setLevelLow(int levelLow);
    void setRotate(double rotate);
    void setCropRect(QRect cropRect);

    void setFileName(QString fileName);
    void setImage(QImage image);
    void setPageLabel(PageLabel *pageLabel);

    int levelHigh()const;
    int levelLow()const;
    double rotate()const;
    QRect cropRect()const;

    QString fileName()const;
    const QImage *image()const;
    QImage convertedImage()const;
    bool valid()const{ return !mFileName.isEmpty(); }

    PageLabel       *pageLabel();
    const PageLabel *pageLabel()const;

    static QImage convertImage(const QImage *srcImage, int high, int low, double rotate, QRect cropRect);

private:
    int mLevelHigh;
    int mLevelLow;
    double mRotate;
    QRect mCropRect;

    QString mFileName;

    QImage       mImage;
    PageLabel   *mpPageLabel = nullptr;
};

inline void Page::setLevelHigh(int levelHigh){
    mLevelHigh = levelHigh;
}
inline void Page::setLevelLow(int levelLow){
    mLevelLow = levelLow;
}
inline void Page::setRotate(double rotate){
    mRotate = rotate;
}
inline void Page::setCropRect(QRect cropRect){
    mCropRect = cropRect;
}

inline void Page::setFileName(QString fileName){
    mFileName = fileName;
}

inline int Page::levelHigh()const{
    return mLevelHigh;
}
inline int Page::levelLow()const{
    return mLevelLow;
}
inline double Page::rotate()const{
    return mRotate;
}
inline QString Page::fileName()const{
    return mFileName;
}
inline QRect Page::cropRect()const{
    return mCropRect;
}

#endif // PAGE_H
