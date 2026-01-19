#include <socket.h>
#include <networking.h>

Socket::Socket() : hSocket(INVALID_SOCKET) { }

Socket::Socket(Socket&& s) {
    if (this == &s) return;
    Close();
    hSocket = s.hSocket;
    Networking::MoveHandler(this, &s);
    s.hSocket = INVALID_SOCKET;
}
Socket& Socket::operator=(Socket &&s)
{
    if (this == &s) return *this;
    Close();
    hSocket = s.hSocket;
    Networking::MoveHandler(this, &s);
    s.hSocket = INVALID_SOCKET;
    return *this;
}
Socket::~Socket()
{
    Close();
}

const HSOCKET &Socket::GetHandle() const
{
    return hSocket;
}

bool Socket::Create(IPVersion version, Protocol protocol) {
    if (hSocket != INVALID_SOCKET)
        return true;
    switch (version)
    {
    case 4:
        hSocket = socket(AF_INET, SOCK_STREAM, protocol);
        break;
    case 6:
        hSocket = socket(AF_INET6, SOCK_STREAM, protocol);
        break;
    default:
        NET_SET_ERROTR(NET_AF_NOSUPPORT);
        return false;
    }
    return hSocket != INVALID_SOCKET;
}

bool Socket::Bind(const IPAddress& address){
    int result = bind(hSocket, address.GetSockAddr(), address.GetSize());
    return result == NOERROR;
}

bool Socket::Listen(const IPAddress& address, int backlog){
    if (Bind(address) == false) return false;
    int result = listen(hSocket, backlog);
    return result == NOERROR;
}

bool Socket::Accept(Socket& connectSocket){
    connectSocket.hSocket = accept(hSocket, nullptr, nullptr);;
    return connectSocket.hSocket != INVALID_SOCKET;
}

bool Socket::Accept(Socket& connectSocket, IPAddress* connectAddress){
    sockaddr addr;
    socklen_t addrLen;
    int result;
    connectSocket.hSocket = accept(hSocket, &addr, &addrLen);
    return connectSocket.hSocket != INVALID_SOCKET;
}

bool Socket::Connect(const IPAddress& address){
    int result = connect(hSocket, address.GetSockAddr(), address.GetSize());
    return result == NOERROR || (result == SOCKET_ERROR && NET_GET_ERROR == NET_EWOULDBLOCK);
    
}

bool Socket::Send(const void* data, int bytes, int& sent) {
    sent = send(hSocket, reinterpret_cast<const char*>(data), bytes, 0);
    return sent != SOCKET_ERROR;
}
bool Socket::SendAll(const void* data, int bytes){
    int totalSent = 0, lastSent = 0;
    bool status = true;
    while (totalSent < bytes && (status = Send(static_cast<const char*>(data) + totalSent, bytes - totalSent, lastSent)))
        totalSent += lastSent;
    return status;
}

bool Socket::Recv(void* dest, int bytes, int& recvd) {
    recvd = recv(hSocket, reinterpret_cast<char*>(dest), bytes, 0);
    return recvd != SOCKET_ERROR;
}
bool Socket::RecvAll(void* data, int bytes){
    int totalRecvd = 0, lastRecv = 0;
    bool status = true;
    while (totalRecvd < bytes && (status = Recv(static_cast<char*>(data) + totalRecvd, bytes - totalRecvd, lastRecv)))
        totalRecvd += lastRecv;
    return status;
}

void Socket::Close()
{
    if (hSocket == INVALID_SOCKET)
        return;
    Networking::UnregisterHandler(this, SocketEventHandler::Any);
    closesocket(hSocket);
    hSocket = INVALID_SOCKET;
}

bool Socket::SetBlocking(bool isBlocking)
{
    unsigned long argument = isBlocking ? 0 : 1;
    return ioctlsocket(hSocket, FIONBIO, &argument) != SOCKET_ERROR;
}

bool Socket::RegisterHandler(SocketEventHandler::Event events, SocketEventHandler::Callback&& handler)
{
    if (hSocket == INVALID_SOCKET)
        return false;
    Networking::RegisterHandler(this, { events, std::forward<SocketEventHandler::Callback>(handler) });
    return true;
}

bool Socket::UnregisterHandler(SocketEventHandler::Event events)
{
    if (hSocket == INVALID_SOCKET)
        return false;
    Networking::UnregisterHandler(this, events);
    return true;
}