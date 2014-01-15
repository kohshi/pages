#ifndef INSPECTORDIALOG_H
#define INSPECTORDIALOG_H

#include <QDialog>

class Page;
class QStandardItemModel;

namespace Ui {
class InspectorDialogClass;
}

class InspectorDialog : public QDialog
{
    Q_OBJECT
    
public:
    explicit InspectorDialog(QWidget *parent = 0);
    ~InspectorDialog();

    void setMainPage(const Page &page);
    
signals:
    void closed();

protected:
    virtual void closeEvent(QCloseEvent *);

private:
    Ui::InspectorDialogClass *ui;

    QStandardItemModel *mpModel;
};

#endif // INSPECTORDIALOG_H
