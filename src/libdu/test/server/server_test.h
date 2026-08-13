#pragma once

#include <QObject>
#include <QSharedPointer>

class ServerTestPrivate;

class ClientRefPrivate;
class ClientRef
{
public:
    ClientRef();

    ~ClientRef();

    ClientRef(const ClientRef & other);
            
    ClientRef& operator= (const ClientRef & other);
            
    ClientRef(ClientRef && other);
            
    ClientRef& operator= (ClientRef && other);

    QString address() const;

    QString info() const;

    quint64 totalArrived() const;

    quint64 totalLost() const;

private:
    friend class ServerTestPrivate;

    QSharedPointer<ClientRefPrivate> _dptr;
};

Q_DECLARE_METATYPE(ClientRef)

class ServerTest 
    : public QObject
{
    Q_OBJECT
public:

    ServerTest(QObject * parent);

    ~ServerTest();

    void open(QString ip, 
        quint16 commandPort, 
        quint16 messagePort);

    void setInfo(QString info_);

    void close();

Q_SIGNALS:

    void clientConnected(ClientRef clientRef);

    void clientDisconnected(ClientRef clientRef);

    void clientLost(ClientRef clientRef);

private:
    ServerTest(const ServerTest & other) = delete;
            
    ServerTest& operator= (const ServerTest & other) = delete;
            
    ServerTest(ServerTest && other) = delete;
            
    ServerTest& operator= (ServerTest && other) = delete;

private:
    QScopedPointer<ServerTestPrivate> _dptr;
};