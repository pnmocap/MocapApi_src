#include "client_test.h"
#include <QThread>
#include <libdu/libdu.h>
#include <QSettings> 
#include <ctime>
#include <ratio>
#include <QTimer>

class ClientTestPrivate 
    : public QObject
{
    Q_OBJECT
public:
    ClientTestPrivate(ClientTest * clientTest_)
        : QObject()
        , _clientTest(clientTest_)
        , _mutexClientConnectParams()
        , _clientConnectParams{0}
        , _client()
        , _updateStatisticsTime(clientTest_)
        , _totalArrived(0)
        , _totalLost(0)
        , _lastPacketIndex(0)
    {
        connect(&_thread, &QThread::started,
            this, &ClientTestPrivate::threadStarted);
        connect(&_thread, &QThread::finished, 
            this, &ClientTestPrivate::threadFinished);
        connect(&_updateStatisticsTime, &QTimer::timeout,
            this, &ClientTestPrivate::updateStatisticsTimeout);
        moveToThread(&_thread);
        _thread.start();

        _updateStatisticsTime.start(1000);
    }

    ~ClientTestPrivate() 
    {
        _thread.exit();
        _thread.wait();
    }

    void setConnectParams(QString localIp,
        QString serverIp,
        quint16 commandPort,
        quint16 messagePort) 
    {
        std::lock_guard<std::mutex> lock(_mutexClientConnectParams);
        {
            auto bytes = localIp.toLocal8Bit();
            Q_ASSERT(bytes.size() < 16);
            ::strncpy_s(_clientConnectParams.localAddress,
                bytes.data(), bytes.size());
        }
        {
            auto bytes = serverIp.toLocal8Bit();
            Q_ASSERT(bytes.size() < 16);
            ::strncpy_s(_clientConnectParams.serverAddress,
                bytes.data(), bytes.size());
        }
        _clientConnectParams.messagePort = messagePort;
        _clientConnectParams.commandPort = commandPort;
    }

public Q_SLOTS:

    void open() 
    {
        Q_ASSERT(nullptr != _client);
        std::lock_guard<std::mutex> lock(_mutexClientConnectParams);
        _client->open(_clientConnectParams);
    }
    
    void setInfo(QString info) 
    {
        Q_ASSERT(nullptr != _client);
        auto info_ = info.toLocal8Bit();
        _client->setInfo(info_.data(), info_.size());
    }

    void close() 
    {
        Q_ASSERT(nullptr != _client);

        _client->close();
    }

private Q_SLOTS:

    void threadStarted()
    {
        _client = std::make_unique<libdu::Client>();
        libdu::Client::AsyncObserver observer_;
        observer_.setConnectedServerCallback(
            [this](const std::string & info) {
            emit _clientTest->serverConnected(QString::fromLocal8Bit(
                info.data(), static_cast<int>(info.size())));
        });
        observer_.setErrorOccurredCallback(
            [this] (std::error_code ec){
            // Brian.Wang todo [28/10/2020] 
            Q_ASSERT(false);
        });
        observer_.setMessageArriveCallback(
            [this](const libdu::Buffer & buffer) {

            auto statistics = std::make_unique<STATISTICS>();
            timespec tc0 = {0};
            timespec_get(&tc0, TIME_UTC);
            std::size_t offset = 0;
            statistics->_packetSize = buffer.size();
            statistics->_packetIndex = static_cast<uint64_t>(buffer[offset]);
            offset += sizeof(uint64_t);
            timespec tc1 = {0};
            buffer[offset].copyTo(&tc1, sizeof(tc1));
            
            if (tc0.tv_nsec > tc1.tv_nsec) {
                statistics->_travelElapsed.tv_sec = tc0.tv_sec - tc1.tv_sec;
                statistics->_travelElapsed.tv_nsec = tc0.tv_nsec - tc1.tv_nsec;
            }
            else {
                statistics->_travelElapsed.tv_sec = tc0.tv_sec - tc1.tv_sec -1;
                statistics->_travelElapsed.tv_nsec = std::nano::den + tc0.tv_nsec - tc1.tv_nsec;
            }
            {
                std::lock_guard<std::mutex> lock(_mutexStatisticsList);
                _statisticsList.push_back(std::move(statistics));
            }
        });
        observer_.setServerLostCallback(
            [this] {
            emit _clientTest->serverLost();
        });
        observer_.setServerDisconnectedCallback(
            [this] {
            emit _clientTest->serverDisconnected();
        });
        _client->setObserver(observer_);
    }

    void threadFinished()
    {
        _client = nullptr;
    }

    void updateStatisticsTimeout() 
    {
        decltype(_statisticsList) statisticsList;
        std::unique_lock<std::mutex> lock(_mutexStatisticsList);
        _statisticsList.swap(statisticsList);
        lock.unlock();
        _totalArrived += statisticsList.size();
    }


public:
    ClientTest * _clientTest;
    QThread _thread;
    std::mutex _mutexClientConnectParams;
    libdu::CLIENT_CONNECT_PARAMS _clientConnectParams;
    std::unique_ptr<libdu::Client> _client;

    struct STATISTICS 
    {
        uint64_t _packetIndex;
        std::size_t _packetSize;
        timespec _travelElapsed;
    };
    std::mutex _mutexStatisticsList;
    std::list<std::unique_ptr<STATISTICS>> _statisticsList;

    QTimer _updateStatisticsTime;
    quint64 _totalArrived;
    quint64 _totalLost;
    quint64 _lastPacketIndex;
};

ClientTest::ClientTest(QObject * parent_) 
    : QObject(parent_)
    , _dptr(new ClientTestPrivate(this))
{}

ClientTest::~ClientTest() 
{
    _dptr.reset();
}

void ClientTest::open(QString localIp,
    QString serverIp,
    quint16 commandPort,
    quint16 messagePort) 
{
    Q_ASSERT(nullptr != _dptr);
    _dptr->setConnectParams(localIp, serverIp,
        commandPort, messagePort);
    QMetaObject::invokeMethod(_dptr.get(),
        &ClientTestPrivate::open);
}

void ClientTest::setInfo(QString info_) 
{
    Q_ASSERT(nullptr != _dptr);

    QMetaObject::invokeMethod(_dptr.get(),
        "setInfo", Q_ARG(QString, info_));
}

void ClientTest::close() 
{
    Q_ASSERT(nullptr != _dptr);

    QMetaObject::invokeMethod(_dptr.get(), 
        &ClientTestPrivate::close);
}

quint64 ClientTest::totalArrived() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_totalArrived;
}

quint64 ClientTest::totalLost() const 
{
    Q_ASSERT(nullptr != _dptr);

    return _dptr->_totalLost;
}

#include "client_test.moc"