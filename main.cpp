#include <QApplication>
#include "ePages.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    ePages w;
    w.show();
    
    return a.exec();
}
