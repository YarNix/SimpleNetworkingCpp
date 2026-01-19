#pragma once
#include <functional>
#include "net_def.h"
#include "address.h"

enum Protocol { TCP = IPPROTO_TCP, UDP = IPPROTO_UDP };

class Socket;

struct SocketEventHandler {
    enum Event : short { None = 0, SocketError = POLLERR, Disconnected = POLLHUP, NormalWrite = POLLWRNORM, NormalRead = POLLRDNORM, Any = ~0, };
    using Callback = std::function<void(Socket&, Event)>;
    Event events;
    Callback callback;
};

class Socket {
    HSOCKET hSocket;
    public:
    Socket();
    Socket(Socket&& s);
    Socket& operator=(Socket&& other);
    Socket(const Socket& s) = delete;
    ~Socket();
    const HSOCKET& GetHandle() const;
    bool Create(IPVersion version, Protocol protocol = TCP);
    bool Bind(const IPAddress& address);
    bool Listen(const IPAddress& address, int backlog);
    bool Accept(Socket& socket);
    bool Accept(Socket& socket, IPAddress* connectAddress);
    bool Connect(const IPAddress& address);
    bool Send(const void* data, int bytes, int& sent);
    bool SendAll(const void* data, int bytes);
    bool Recv(void* dest, int bytes, int& recvd);
    bool RecvAll(void* dest, int bytes);
    void Close();
    bool SetBlocking(bool isBlocking);
    bool RegisterHandler(SocketEventHandler::Event events, SocketEventHandler::Callback&& handler);
    bool UnregisterHandler(SocketEventHandler::Event events);

    struct Hash{
        using hash_type = std::hash<HSOCKET>;
        using is_transparent = void;
        size_t operator()(Socket* const &p) const noexcept { return hash_type()(p->GetHandle()); }
        size_t operator()(HSOCKET const &h) const noexcept { return hash_type()(h); }
    };

    struct Equal{
        using equal_type = std::equal_to<HSOCKET>;
        using is_transparent = void;
        bool operator()(HSOCKET const &h, Socket* const &p) const { return equal_type()(h, p->GetHandle()); }
        bool operator()(Socket* const &p, HSOCKET const &h) const { return equal_type()(p->GetHandle(), h); }
        bool operator()(Socket* const &p_x, Socket* const &p_y) const { return equal_type()(p_x->GetHandle(), p_y->GetHandle()); }
    };
};