#pragma once
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <thread>
#include <condition_variable>
#include "net_def.h"
#include "net_error.h"
#include "socket.h"

class Networking
{
    static std::thread netWorker;
    static std::mutex registerMutex;
    static std::condition_variable shouldPoll;
    static std::vector<pollfd> pollInfo;
    static std::unordered_map<Socket*, std::vector<SocketEventHandler>, Socket::Hash, Socket::Equal> registered;
    static bool started;
    public:
    static int volatile timeOut;
    Networking();
    ~Networking();
    Networking(const Networking& net) = delete;
    Networking(Networking&& net) = delete;
    static void MoveHandler(Socket* oldSocket, Socket* newSocket);
    static void RegisterHandler(Socket* socket, SocketEventHandler&& handler);
    static void UnregisterHandler(Socket* socket, SocketEventHandler::Event event);
    private:
    static void TryCallback(Socket* const &socket, std::vector<SocketEventHandler> const &handlers, SocketEventHandler::Event event);
    static void Remove(HSOCKET socketHandle, SocketEventHandler::Event event = SocketEventHandler::None);
    static void RemovePollInfo(HSOCKET socketHandle);
    static void Frame();
};
