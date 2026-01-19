#include <networking.h>

bool Networking::started = false;
std::thread Networking::netWorker;
std::mutex Networking::registerMutex;
std::condition_variable Networking::shouldPoll;
std::vector<pollfd> Networking::pollInfo;
std::unordered_map<Socket*, std::vector<SocketEventHandler>, Socket::Hash, Socket::Equal> Networking::registered;
int volatile Networking::timeOut = 100;

Networking::Networking()
{
    if (started) return;
    #ifdef YNX_NET_WIN
    WSADATA data;
    if (WSAStartup(MAKEWORD(2, 2), &data) != NOERROR){
        logger << "Can't start Windows Socket API\n" << FormatError(NET_GET_ERROR);
        return;
    }
    #endif
    started = true;
    netWorker = std::thread(Networking::Frame);
}

Networking::~Networking()
{
    #ifdef YNX_NET_WIN
    WSACleanup();
    #endif
    started = false;
    shouldPoll.notify_all();
    netWorker.join();
}

void Networking::MoveHandler(Socket* newSocket, Socket* oldSocket)
{
    auto it = registered.find(oldSocket);
    if (it == registered.end()) return;
    auto vec = std::move(it->second);
    registered.erase(it);
    registered[newSocket] = std::move(vec);
}

void Networking::RegisterHandler(Socket* socket, SocketEventHandler&& handler)
{
    using enum SocketEventHandler::Event;
    std::unique_lock<std::mutex> lock(registerMutex);
    size_t b4register = registered.size();
    registered[socket].emplace_back(handler);
    // Update pollInfo
    short events = handler.events;
    // Only include read & write poll
    events &= (NormalRead | NormalWrite);
    if (registered.size() > b4register)
        pollInfo.push_back({ socket->GetHandle(), events });
    else
    {
        auto it = std::find_if(pollInfo.begin(), pollInfo.end(), [fd = socket->GetHandle()] (const pollfd& p) { return p.fd == fd; });
        if (it == pollInfo.end())
            pollInfo.push_back({ socket->GetHandle(), events });
        else
            it->events |= events;
    }
    lock.unlock();
    shouldPoll.notify_all();
}

void Networking::RemovePollInfo(HSOCKET socketHandle) {
    auto it = std::find_if(pollInfo.begin(), pollInfo.end(), [fd = socketHandle](pollfd const& pfd){ return pfd.fd == fd; });
    if (it != pollInfo.end())
    pollInfo.erase(it);
}

void Networking::UnregisterHandler(Socket* socket, SocketEventHandler::Event event)
{
    using enum SocketEventHandler::Event;
    std::unique_lock<std::mutex> lock(registerMutex);
    auto it = registered.find(socket);
    if (it == registered.end())
        return;
    if (event == Any){
        registered.erase(it);
        RemovePollInfo(socket->GetHandle());
        return;
    }
    auto& vec = it->second;
    vec.erase(std::remove_if(vec.begin(), vec.end(), [=](SocketEventHandler const& ehandler){ return ehandler.events == event; }), vec.end());
    if (vec.size() == 0){
        registered.erase(it);
        RemovePollInfo(socket->GetHandle());
    }
    lock.unlock();
    shouldPoll.notify_all();
}

void Networking::TryCallback(Socket* const &socket, std::vector<SocketEventHandler> const &handlers, SocketEventHandler::Event event)
{
    for (SocketEventHandler const &handler : handlers)
        if (handler.events & event)
            handler.callback(*socket, event);
}

void Networking::Remove(HSOCKET socketHandle, SocketEventHandler::Event error_event)
{
    std::unique_lock<std::mutex> lock(registerMutex);
    auto it = registered.find(socketHandle);
    if (it == registered.end())
        return;
    auto socket = std::move(it->first);
    auto vector = std::move(it->second);
    registered.erase(it);
    RemovePollInfo(socket->GetHandle());
    lock.unlock();
    TryCallback(socket, vector, error_event);
}

void Networking::Frame()
{
    using enum SocketEventHandler::Event;
    {
        std::unique_lock<std::mutex> lock(registerMutex);
        registered.clear();
        pollInfo.clear();
    }
    std::vector<pollfd> copyInfo;
    while (started){
        std::unique_lock<std::mutex> lock(registerMutex);
        // Wait until there're something to poll
        if(!shouldPoll.wait_for(lock, std::chrono::seconds(5), []{ return pollInfo.size() > 0 || !started; }))
            continue;
        if (!started) break;
        copyInfo = pollInfo;
        lock.unlock();
        if(pollsocket(copyInfo.data(), copyInfo.size(), timeOut) > 0) {
            for (auto const &pollResult : copyInfo)
            {
                auto revents = pollResult.revents;
                if (revents & SocketError) {
                    logger << "Socket[" << std::hex << pollResult.fd << std::dec << "] failed!\n";
                    Remove(pollResult.fd, SocketError);
                    continue;
                }
                if (revents & POLLNVAL) {
                    logger << "Invalid socket[" << std::hex << pollResult.fd << std::dec << "] polled!\n";
                    Remove(pollResult.fd, SocketError);
                    continue;
                }
                if (revents & Disconnected) {
                    logger << "Socket[" << std::hex << pollResult.fd << std::dec << "] disconnected!\n";
                    Remove(pollResult.fd, Disconnected);
                    continue;
                }
                auto it = registered.find(pollResult.fd);
                auto const& socket = it->first;
                auto const& clist = it->second;
                if (revents & NormalRead)
                    TryCallback(socket, clist, NormalRead);
                if (revents & NormalWrite)
                    TryCallback(socket, clist, NormalWrite);
            }
        }
    }
}