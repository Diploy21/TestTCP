#include "TCPServer.h"

#include <string>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <algorithm>


TCPServer::TCPServer()
{

}

TCPServer::~TCPServer()
{
    for(auto Socket : mSocketsList)
    {
        if(Socket != -1)
            close(Socket);
    }

    if(mFileDescriptor != -1)
        close(mFileDescriptor);
}

bool TCPServer::openComChannel()
{

    mFileDescriptor = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);

    if (mFileDescriptor == -1)
    {
        perror("socket");
        return 1;
    }

    int opt = 1;
    if (setsockopt(mFileDescriptor, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1)
    {
        perror("setsockopt");
        return 1;
    }

    sockaddr_in Address{};
    Address.sin_family = AF_INET;
    Address.sin_addr.s_addr = inet_addr(mIp.c_str());
    Address.sin_port = htons(mPort);

    if (bind(mFileDescriptor, reinterpret_cast<sockaddr*>(&Address), sizeof(Address)) == -1)
    {
        perror("bind");
        return 1;
    }

    if (listen(mFileDescriptor, BACKLOG) == -1)
    {
        perror("listen");
        return 1;
    }

    return true;
}

void TCPServer::closeComChannel()
{
    if (mFileDescriptor != -1)
    {
        close(mFileDescriptor);
        mFileDescriptor = -1;
    }
}

void TCPServer::setAuthData(std::string address)
{
    auto selector = address.find(":");

    mIp = address.substr(0, selector);
    mPort = std::stoi(address.substr(selector, address.size()));
}

void TCPServer::setAuthData(std::string ip, int port)
{
    mIp = ip;
    mPort = port;
}

void TCPServer::writeData(string data)
{
    data += "\n";
    write(mCurrentSocket, data.c_str(), data.size());
}

string TCPServer::readData()
{
    string result;

    char buffer[4096];
    ssize_t bytesRead;

    bytesRead = read(mCurrentSocket, buffer, sizeof(buffer));

    if(bytesRead <= 0)
    {
        return {};
    }
    else
    {
        result = string(buffer, bytesRead);
    }


    return result;

}

int TCPServer::getActiveSocketsCounter() const
{
    return mSocketsList.size();
}

int TCPServer::getCurrentSocket() const
{
    return mCurrentSocket;
}

int TCPServer::getAllSocketsCounter() const
{
    return mGeneralSocketCounter;
}

void TCPServer::setSocketDescriptor(const int descriptor)
{
    mSocketsList.push_back(descriptor);
    mGeneralSocketCounter += 1;
}

void TCPServer::deleteSocketDescriptor(int descriptor)
{
    auto iter = std::find(mSocketsList.begin(), mSocketsList.end(), descriptor);

    if(mCurrentSocket == *iter)
        mCurrentSocket = 0;

    close(*iter);

    mSocketsList.erase(iter);
}

int TCPServer::selectSocket(int socket)
{
    auto iter = std::find(mSocketsList.begin(), mSocketsList.end(), socket);

    if(iter != mSocketsList.end())
        mCurrentSocket = *iter;
    else
        mCurrentSocket = -1;

    return mCurrentSocket;
}


