#include "message_send.h"
#include "document.h"
#include "writer.h"
#include "stringbuffer.h"
#include "error\en.h"
#include "DataType.h"
#include <iostream>

MessageSend::MessageSend()
    : m_ip("")
    , m_port(255)
    , m_connect(false)
{
}

MessageSend::~MessageSend()
{
}

void MessageSend::IPSetting(std::string ip)
{
    m_ip = ip;
    m_port = CMD_PORT;
    return;
}

void MessageSend::start()
{
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        std::cout << "Failed to load Winsock: " << GetLastError() << std::endl;
        return;
    }
    sockaddr_in server_address;

    tcp_socket = socket(AF_INET, SOCK_STREAM, 0);
    server_address.sin_family = AF_INET;
    if (m_ip.empty())
    {
        return;
    }
    else
    {
        server_address.sin_addr.S_un.S_addr = inet_addr(m_ip.c_str());
    }
    server_address.sin_port = htons(m_port);
    int server_len = sizeof(server_address);

    if (connect(tcp_socket, (struct  sockaddr*)&server_address, server_len) == INVALID_SOCKET) 
    {
        std::cout << "Connect failed: " << GetLastError() << std::endl;
        m_connect = false;
        return;
    }
    struct timeval timeout = { 3,0 };
    setsockopt(tcp_socket, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout));
    setsockopt(tcp_socket, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));
    m_connect = true;
}

void MessageSend::stop()
{
    closesocket(tcp_socket);
    WSACleanup();
    m_connect = false;

}

bool MessageSend::isConnect()
{
    return m_connect;
}

void MessageSend::sendMessage(const char* message, int len)
{
    int res = send(tcp_socket, message, len, 0);
    return;
}

void MessageSend::syncConfig()
{
    int sendSize = sizeof(MocapApi::MESSAGE);
    MocapApi::MESSAGE* reqSyn = new MocapApi::MESSAGE();

    reqSyn->bytesLength = sendSize;

    sendMessage((char*)reqSyn, sendSize);
    return;
}
