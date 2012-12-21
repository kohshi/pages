#ifndef PAGE_H
#define PAGE_H

#include <QString>

class QImage;
class PageLabel;

class Page
{
public:
    Page();

    void setLevelHigh(int levelHigh);
    void setLevelLow(int levelLow);

    void setFileName(QString fileName);
    void setImage(const QImage *image);
    void setPageLabel(PageLabel *pageLabel);

    int levelHigh()const;
    int levelLow()const;

    QString fileName()const;
    const QImage *image()const;
    PageLabel       *pageLabel();
    const PageLabel *pageLabel()const;

private:
    int mLevelHigh;
    int mLevelLow;

    QString mFileName;

    const QImage *mpImage;
    PageLabel    *mpPageLabel;
};

inline void Page::setLevelHigh(int levelHigh){
    mLevelHigh = levelHigh;
}
inline void Page::setLevelLow(int levelLow){
    mLevelLow = levelLow;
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
inline QString Page::fileName()const{
    return mFileName;
}

#endif // PAGE_H
