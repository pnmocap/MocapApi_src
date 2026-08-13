#pragma once

#include "socket.h"
#include "DataDefine.h"


class MessageSend
{
public:
    MessageSend();
    ~MessageSend();

public:
    void start();
    void stop();
    bool isConnect();
    void sendMessage(const char* message, int len);

    void syncConfig();
    void IPSetting(std::string ip);

private:
    std::string m_ip;
    int m_port;
    SOCKET tcp_socket;
    bool m_connect;
};
