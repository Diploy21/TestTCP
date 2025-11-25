#ifndef ICONNECTION_H
#define ICONNECTION_H

#include <string>

enum ConnectionType
{
    COMPORT,
    TCPSOCK
};

using CType = ConnectionType;


class IConnection
{
public:
    IConnection() {}
    virtual ~IConnection() {}

    virtual bool openComChannel() = 0;
    virtual void closeComChannel() = 0;

    virtual int getFileDecscriptor() = 0;

    virtual void setAuthData(std::string portName) = 0;
    virtual void setAuthData(std::string ip, int port) = 0;

    virtual void writeData(std::string data) = 0;
    virtual std::string readData() = 0;

    virtual CType type() = 0;
};

#endif // ICONNECTION_H
