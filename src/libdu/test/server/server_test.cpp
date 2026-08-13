#include "server_test.h"
#include <QThread>
#include "libdu/libdu.h"
#include <QMetaObject>
#include <QAtomicInteger>
#include <QMap>
#include <QDateTime>
#include <QTimer>
#include <random>
#include <ctime>

namespace {
    class TypesRegisterGuard
    {
    public:
        TypesRegisterGuard()
        {
            qRegisterMetaType<ClientRef>();
        }

        ~TypesRegisterGuard()
        {
        }
    };

    template<typename Value, std::size_t Size>
    std::vector<Value> generate_packet(void)
    {
        std::vector<Value> r;
        r.reserve(Size);
        std::random_device rd;  // 将用于为随机数引擎获得种子
        std::mt19937 gen(rd()); // 以播种标准 mersenne_twister_engine
        std::uniform_int_distribution<Value> dis;
        for (std::size_t i = 0; i < Size; ++i) {
            r.push_back(dis(gen));
        }
        return std::move(r);
    }

    const std::unique_ptr<TypesRegisterGuard> gTypesRegisterGuard = std::make_unique<TypesRegisterGuard>();


}

class ServerTestPrivate 
    : public QObject
{
    Q_OBJECT
public:
    ServerTestPrivate(ServerTest * serverTest_);

    ~ServerTestPrivate();

    void setConnectParams(QString ip,
        quint16 commandPort,
        quint16 messagePort);

public Q_SLOTS:

    void open();

    void setInfo(QString info_);

    void close();

private:
    ServerTest * _serverTest;
    QThread _thread;
    std::unique_ptr<libdu::Server> _server;
    std::mutex _mutexServerConnectParams;
    libdu::SERVER_CONNECT_PARAMS _serverConnectParams;
    QMap<std::size_t, QSharedPointer<ClientRefPrivate>> _clientRefMap;
    QTimer _timer;

    uint64_t _packetIndex;
    
    

private Q_SLOTS:

    void thread_started();

    void thread_finished();

    void sendPacket();

private:
    ClientRef to(libdu::ClientRef client_);
};

class ClientRefPrivate 
{
public:
    ClientRefPrivate()
        : _timeOnline(QDateTime::currentDateTime())
        , _address()
        , _info()
        , _totalArrived(0)
        , _totalLost(0)
    {}

    const QDateTime _timeOnline;

    QString _address;

    QString _info;

    QAtomicInteger<quint64> _totalArrived;

    QAtomicInteger<quint64> _totalLost;

    
};

ServerTestPrivate::ServerTestPrivate(ServerTest * serverTest_)
    : QObject()
    , _serverTest(serverTest_)
    , _thread()
    , _server()
    , _mutexServerConnectParams()
    , _serverConnectParams{0}
    , _clientRefMap()
    , _packetIndex(0)
{
    connect(&_thread, &QThread::started,
        this, &ServerTestPrivate::thread_started);
    connect(&_thread, &QThread::finished,
        this, &ServerTestPrivate::thread_finished);
    connect(&_timer, &QTimer::timeout, 
        this, &ServerTestPrivate::sendPacket);

    moveToThread(&_thread);

    _timer.moveToThread(&_thread);
    _thread.start();
    
}

ServerTestPrivate::~ServerTestPrivate() 
{
    _thread.exit();
    _thread.wait();
}

void ServerTestPrivate::setConnectParams(QString ip,
    quint16 commandPort,
    quint16 messagePort) 
{
    std::lock_guard<std::mutex> lock(_mutexServerConnectParams);
    auto bytes = ip.toLocal8Bit();
    Q_ASSERT(bytes.size() < 16);
    ::strncpy_s(_serverConnectParams.serverAddress,
        bytes.data(), bytes.size());
    _serverConnectParams.messagePort = messagePort;
    _serverConnectParams.commandPort = commandPort;
}

void ServerTestPrivate::thread_started() 
{
    _server = std::make_unique<libdu::Server>();
    libdu::Server::AsyncObserver observer_;
    observer_.setClientConnectedCallback(
        [this](libdu::ClientRef client) {
        emit _serverTest->clientConnected(to(client));
    });
    observer_.setClientDisconnectedCallback(
        [this](libdu::ClientRef client) {
        emit _serverTest->clientDisconnected(to(client));
    });
    observer_.setClientLostCallback(
        [this](libdu::ClientRef client) {
        emit _serverTest->clientLost(to(client));
    });
    observer_.setErrorOccurredCallback(
        [this](std::error_code error_) {
        // Brian.Wang todo [28/10/2020] 
        Q_ASSERT(false);
    });
    observer_.setMessageArrivedCallback(
        [this](const libdu::Buffer & buf, libdu::ClientRef client) {
        // Brian.Wang todo [28/10/2020] 
        Q_ASSERT(false);
    });
    _server->setObserver(observer_);
    
}

void ServerTestPrivate::open() 
{
    Q_ASSERT(nullptr != _server);
    std::lock_guard<std::mutex> lock(_mutexServerConnectParams);
    _server->open(_serverConnectParams);
    _timer.start(500);
}

void ServerTestPrivate::thread_finished() 
{
    _server = nullptr;
}

void ServerTestPrivate::sendPacket() 
{
    libdu::MutableBuffer buffer;
    buffer.append(++_packetIndex);
    timespec ts = {0};
    timespec_get(&ts, TIME_UTC);
    buffer.append(&ts, sizeof(ts));
    const int kCountOfNumbers = 1024;
    buffer.reserve(buffer.size() + kCountOfNumbers * sizeof(uint32_t));
    auto data = generate_packet<uint32_t, kCountOfNumbers>();
    buffer.append(data.data(), data.size() * sizeof(uint32_t));
    _server->send(buffer);
}

void ServerTestPrivate::setInfo(QString info_) 
{
    auto info = info_.toLocal8Bit();
    _server->setInfo(info.data(), info.size());
}

void ServerTestPrivate::close() 
{
    Q_ASSERT(nullptr != _server);

    _server->close();
}

namespace {
    QSharedPointer<ClientRefPrivate> createClientRefPrivate(libdu::ClientRef client_) 
    {
        QSharedPointer < ClientRefPrivate> clientRef(new ClientRefPrivate);
        clientRef->_address = QString("%1:%2")
            .arg(client_.address())
            .arg(client_.port());
        auto info_ = client_.info();
        clientRef->_info = QString::fromLocal8Bit(
            info_.data(), static_cast<int>(info_.size()));
        return clientRef;
    }
}

ClientRef ServerTestPrivate::to(libdu::ClientRef client_) 
{
    auto iter = _clientRefMap.find(client_.tag());
    if (iter != _clientRefMap.end()) {
        ClientRef client;
        client._dptr = iter.value();
        return client;
    }
    else {
        ClientRef client;
        client._dptr = createClientRefPrivate(client_);
        _clientRefMap.insert(client_.tag(), client._dptr);
        return client;
    }
}


ClientRef::ClientRef() 
    : _dptr(nullptr)
{}

ClientRef::~ClientRef() 
{}

ClientRef::ClientRef(const ClientRef & other) 
    : _dptr(other._dptr)
{}

ClientRef& ClientRef::operator= (const ClientRef & other) 
{
    _dptr = other._dptr;
    return *this;
}

ClientRef::ClientRef(ClientRef && other) 
    : _dptr(std::move(other._dptr))
{}

ClientRef& ClientRef::operator= (ClientRef && other) 
{
    _dptr = std::move(other._dptr);
    return *this;
}

QString ClientRef::address() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_address;
}

QString ClientRef::info() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_info;
}

quint64 ClientRef::totalArrived() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_totalArrived;
}

quint64 ClientRef::totalLost() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_totalLost;
}

ServerTest::ServerTest(QObject * parent) 
    : QObject(parent)
    , _dptr(new ServerTestPrivate(this))
{}

ServerTest::~ServerTest() 
{
    _dptr.reset();
}

void ServerTest::setInfo(QString info_) 
{
    Q_ASSERT(_dptr);
    
    QMetaObject::invokeMethod(_dptr.get(), "setInfo",
        Q_ARG(QString, info_));
}

void ServerTest::open(QString ip,
    quint16 commandPort,
    quint16 messagePort) 
{
    Q_ASSERT(_dptr);

    _dptr->setConnectParams(ip, commandPort, messagePort);
    QMetaObject::invokeMethod(_dptr.get(), 
        &ServerTestPrivate::open);
}

void ServerTest::close() 
{
    Q_ASSERT(_dptr);

    QMetaObject::invokeMethod(_dptr.get(), 
        &ServerTestPrivate::close);
}

#include "server_test.moc"