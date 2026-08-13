#pragma once

#include <QObject>
#include "libdu/libdu.h"
class ServerPrivate;
class Server 
    : public QObject
{
    Q_OBJECT
public:
    Server(QObject * parent = nullptr);

    ~Server();


    using ClientConnectedCallback = std::function<void(ClientRef /*client*/)>;


    using ClientDisconnectedCallback = std::function<void(ClientRef /*client*/)>;

    using ClientLostCallback = std::function<void(ClientRef /*client*/)>;

    using ErrorOccurredCallback = std::function<void(std::error_code /*error_*/)>;

    using MessageArrivedCallback = std::function<void(const Buffer & /*buf*/, ClientRef /*client*/)>;

private:
    QScopedPointer<ServerPrivate> _dptr;
};