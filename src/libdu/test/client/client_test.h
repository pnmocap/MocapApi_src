#pragma once
#include <QObject>

class ClientTestPrivate;
class ClientTest 
    : public QObject
{
    Q_OBJECT
public:
    explicit ClientTest(QObject * parent_ = nullptr);

    ~ClientTest();

    void setInfo(QString info_);

    void open(QString localIp, 
        QString serverIp,
        quint16 commandPort, 
        quint16 messagePort);

    void close();

    quint64 totalArrived() const;

    quint64 totalLost() const;

    

    

Q_SIGNALS:
    void serverConnected(QString);

    void serverLost();

    void serverDisconnected();

private:
    ClientTest(const ClientTest & other) = delete;
            
    ClientTest& operator= (const ClientTest & other) = delete;
            
    ClientTest(ClientTest && other) = delete;
            
    ClientTest& operator= (ClientTest && other) = delete;

private:
    QScopedPointer<ClientTestPrivate> _dptr;
};