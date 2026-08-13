#ifndef CLIENT_DIALOG_H
#define CLIENT_DIALOG_H

#include <QDialog>

class ClientDialogPrivate;
class ClientDialog : public QDialog
{
    Q_OBJECT

public:
    explicit ClientDialog(QWidget *parent = nullptr);
    ~ClientDialog();

private:
    QScopedPointer<ClientDialogPrivate> _dptr;
};

#endif // CLIENT_DIALOG_H
