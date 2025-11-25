#include <memory>

#include "Connections/ConnectionServer.h"

int main(int argc, char *argv[])
{
    std::unique_ptr<IConnection> connectionType;

    connectionType = std::make_unique<TCPServer>();

    std::shared_ptr<ConnectionServer> Server = std::make_shared<ConnectionServer>(std::move(connectionType));

    if(!Server->openServer())
    {
        return 1;
    }

    auto result = Server->exec();

    Server->closeServer();
    return result;
}
