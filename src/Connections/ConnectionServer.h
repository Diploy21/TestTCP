#ifndef CONNECTIONSERVER_H
#define CONNECTIONSERVER_H

#include <string>
#include <map>

#include "Interfaces/IConnection.h"
#include "TCP/TCPServer.h"
#include <memory>

using std::string;
using std::pair;

enum CMD
{
    TIME,
    STATS,
    CLOSESOCK,
    ECHO,
    QUIT
};



class ConnectionServer
{
public:
    ConnectionServer(std::unique_ptr<IConnection> ServerType);
    ~ConnectionServer();

    bool openServer();
    void closeServer();

    void setServerSocket(int socket);
    pair<CMD, string> readRequest();

    void sendResponse(string Msg);

    int exec();

private:
    void parseRequest(string buffer, CMD &Request);

private:
    std::map<string, CMD> mCmdList;
    std::unique_ptr<IConnection> mServer;
    int mEpollFD;
};


#endif // CONNECTIONSERVER_H
