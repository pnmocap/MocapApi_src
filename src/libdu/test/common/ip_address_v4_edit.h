#pragma once
#include <QWidget>

class QIPAddressV4EditPrivate;

class QIPAddressV4Edit : public QWidget
{
    Q_OBJECT
public:
    QIPAddressV4Edit(QWidget* pParent = 0);
    ~QIPAddressV4Edit();

    void setText(const QString &text);
    QString text();
    void setStyleSheet(const QString &styleSheet);

signals:
    void textchanged(const QString& text);
    void textedited(const QString &text);

private:
    QScopedPointer<QIPAddressV4EditPrivate> _dptr;
};