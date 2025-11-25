#include "ConnectionServer.h"

#include <algorithm>
#include <vector>
#include <string>
#include <sstream>
#include <chrono>
#include <ctime>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <errno.h>


ConnectionServer::ConnectionServer(std::unique_ptr<IConnection> ServerType)
    : mServer(std::move(ServerType))
{
    mCmdList["time"] = TIME;
    mCmdList["stats"] = STATS;
    mCmdList["shutdown"] = QUIT;
}

ConnectionServer::~ConnectionServer()
{ }


int ConnectionServer::exec()
{
    int returnCode = 0;
    mEpollFD = epoll_create1(0);

    if (mEpollFD == -1)
    {
        perror("epoll_create1");
        closeServer();
        returnCode = 1;
    }

    epoll_event EPollEv{};
    EPollEv.events = EPOLLIN | EPOLLOUT;
    EPollEv.data.fd = mServer->getFileDecscriptor();

    if (epoll_ctl(mEpollFD, EPOLL_CTL_ADD, mServer->getFileDecscriptor(), &EPollEv) == -1)
    {
        perror("epoll_ctl: server_fd");
        closeServer();
        close(mEpollFD);
        returnCode = 1;
    }

    std::vector<epoll_event> ListEvents(MAX_EVENTS);
    char buffer[4096];

    bool running = true;

    while (running)
    {
        int nfds = epoll_wait(mEpollFD, ListEvents.data(), static_cast<int>(ListEvents.size()), -1);

        if (nfds == -1)
        {
            if (errno == EINTR)
                continue;

            perror("epoll_wait");
            returnCode = 1;
            break;
        }

        if(nfds == 0)
        {
            continue;
        }
        else
        {
            for (int i = 0; i < nfds; ++i)
            {
                if(!running)
                    break;

                int CurrentFD = ListEvents[i].data.fd;
                uint32_t CurrentEv = ListEvents[i].events;

                if (CurrentFD == mServer->getFileDecscriptor() && mServer->type() == CType::TCPSOCK)
                {
                    auto TcpServer = dynamic_cast<TCPServer*>(mServer.get());

                    while (true)
                    {
                        sockaddr_in ClientAddress{};
                        socklen_t ClientLen = sizeof(ClientAddress);

                        int ClientFD = accept4(mServer->getFileDecscriptor(), reinterpret_cast<sockaddr*>(&ClientAddress),
                                               &ClientLen, SOCK_NONBLOCK);
                        if (ClientFD == -1)
                        {
                            if (errno == EAGAIN || errno == EWOULDBLOCK)
                                break;

                            perror("accept4");
                            continue;
                        }

                        epoll_event ClientEV{};
                        ClientEV.events = EPOLLIN | EPOLLRDHUP | EPOLLERR;
                        ClientEV.data.fd = ClientFD;

                        TcpServer->setSocketDescriptor(ClientFD);


                        if (epoll_ctl(mEpollFD, EPOLL_CTL_ADD, ClientFD, &ClientEV) == -1)
                        {
                            perror("epoll_ctl: client_fd");
                            close(ClientFD);
                        }
                    }
                }
                else
                {
                    auto TcpServer = dynamic_cast<TCPServer*>(mServer.get());                    if (CurrentEv & (EPOLLERR | EPOLLHUP | EPOLLRDHUP))
                    {
                        epoll_ctl(mEpollFD, EPOLL_CTL_DEL, CurrentFD, nullptr);
                        TcpServer->deleteSocketDescriptor(CurrentFD);
                        continue;
                    }

                    setServerSocket(CurrentFD);
                    pair<CMD, string> Request = readRequest();

                    switch(Request.first)
                    {
                    case TIME:
                    {
                        auto UTCTime= std::chrono::system_clock::now();
                        std::time_t Timestamp = std::chrono::system_clock::to_time_t(UTCTime);

                        char buffer[50];
                        strftime(buffer, sizeof(buffer), "%Y-%d-%m %H:%M:%S", std::localtime(&Timestamp));

                        sendResponse(string(buffer));
                        break;
                    }
                    case STATS:
                    {
                        std::stringstream Response;

                        Response << "Active: " <<
                        std::to_string(TcpServer->getActiveSocketsCounter()) <<
                        " , general: " <<
                        std::to_string(TcpServer->getAllSocketsCounter());

                        sendResponse(Response.str());
                        break;
                    }
                    case QUIT:
                    {
                        running = false;
                        break;
                    }
                    case CLOSESOCK:
                    {
                        //epoll_ctl(mEpollFD, EPOLL_CTL_DEL, CurrentFD, nullptr);
                        //TcpServer->deleteSocketDescriptor(CurrentFD);
                        break;
                    }
                    case ECHO:
                    {
                        sendResponse(Request.second);
                    }
                    }
                }
            }
        }
    }

    close(mEpollFD);


    return returnCode;
}

bool ConnectionServer::openServer()
{
   mServer->setAuthData("127.0.0.1", 8501);

   return mServer->openComChannel();
}

void ConnectionServer::closeServer()
{
    mServer->closeComChannel();
}

void ConnectionServer::sendResponse(string text)
{
    mServer->writeData(text);
}

void ConnectionServer::setServerSocket(int socket)
{
    auto TcpServer = dynamic_cast<TCPServer*>(mServer.get());
    TcpServer->selectSocket(socket);
}

pair<CMD, string> ConnectionServer::readRequest()
{
    auto rawData = mServer->readData();
    pair<CMD, string> Result;

    CMD ResponseCMD = ECHO;

    if(rawData.empty())
        ResponseCMD = CLOSESOCK;
    else
        parseRequest(rawData, ResponseCMD);

    Result = std::make_pair(ResponseCMD, rawData);

    return Result;
}

void ConnectionServer::parseRequest(string buffer, CMD &ResponseCMD)
{
    if(buffer[0] == '/')
    {
        auto cmd = buffer.substr(1);
        cmd.erase(std::remove_if(cmd.begin(), cmd.end(), [](unsigned char c) {
            return c == '\r' || c == '\n'; }), cmd.end());

        if(mCmdList.find(cmd) != mCmdList.end())
            ResponseCMD = mCmdList[cmd];
    }
}


