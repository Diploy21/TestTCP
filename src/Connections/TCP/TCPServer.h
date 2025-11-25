#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <vector>
#include "../Interfaces/IConnection.h"

constexpr int MAX_EVENTS = 10;
constexpr int BACKLOG = 10;

using std::vector;
using std::string;

class TCPServer : public IConnection
{
public:
    TCPServer();
    ~TCPServer();

    bool openComChannel() override;
    void closeComChannel() override;

    int getFileDecscriptor() override { return mFileDescriptor; }

    void setAuthData(string address) override;
    void setAuthData(string ip, int port) override;

    void writeData(string data) override;
    string readData() override;

    inline CType type() override { return CType::TCPSOCK; }

    int getCurrentSocket() const;

    int getActiveSocketsCounter() const;
    int getAllSocketsCounter() const;

    void setSocketDescriptor(const int descriptor);
    void deleteSocketDescriptor(int descriptor);
    int selectSocket(int socket);


private:
    int mFileDescriptor{0};
    vector<int> mSocketsList;
    int mGeneralSocketCounter{0};
    int mCurrentSocket{0};

    string mIp;
    int mPort;
};

#endif // TCPSERVER_H
