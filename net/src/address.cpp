#include <address.h>

static bool ResolveName(const char* nodeName, int& family, void* address) {
    addrinfo hints = {};
    hints.ai_family = family;
    addrinfo* result = nullptr;
    if (getaddrinfo(nodeName, nullptr, &hints, &result) != NOERROR) {
        logger << FormatError(NET_GET_ERROR);
        return false;
    }
    family = result->ai_family;
    switch(family){
        case AF_INET:
            memcpy(address, &reinterpret_cast<sockaddr_in *>(result->ai_addr)->sin_addr, sizeof(in_addr));
            break;
        case AF_INET6:
            memcpy(address, &reinterpret_cast<sockaddr_in6 *>(result->ai_addr)->sin6_addr, sizeof(in6_addr));
            break;
        default:
            logger << "Unsupported address family!\n";
            freeaddrinfo(result);
            return false;
    }
    freeaddrinfo(result);
    return true;
}

static bool GetLocalIp(int family, void* address){
    char hostName[256];
    if (gethostname(hostName, sizeof(hostName)) == SOCKET_ERROR){
        logger << FormatError(NET_GET_ERROR);
        return false;
    }
    return ResolveName(hostName, family, address);
}

IPv4Address::IPv4Address(u_long address, u_short port) : addr{AF_INET, htons(port)} {
    addr.sin_addr.s_addr = address;
};

IPv4Address::IPv4Address(AddressType type, u_short port) : addr{AF_INET, htons(port)} {
    switch (type)
    {
    case LoopBack:
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); 
        return;
    case Remote:
        addr.sin_addr.s_addr = INADDR_ANY;
        return;
    case Router:
        if(GetLocalIp(AF_INET, &addr.sin_addr))
            return;
    }
    throw std::runtime_error("Failed to intialized address");
}

const sockaddr* IPv4Address::GetSockAddr() const
{
    return reinterpret_cast<const sockaddr *>(&addr);
    
}

size_t IPv4Address::GetSize() const
{
    return sizeof(addr);
}

IPv6Address::IPv6Address(u_char address[16], u_short port) : addr{AF_INET6, port}
{
    memcpy(addr.sin6_addr.s6_addr, address, 16);
}

IPv6Address::IPv6Address(AddressType type, u_short port) : addr{AF_INET6, port}
{
    switch (type)
    {
    case LoopBack:
        IN6_SET_ADDR_LOOPBACK(&addr.sin6_addr);
        return;
    case Remote:
        IN6_SET_ADDR_UNSPECIFIED(&addr.sin6_addr);
        return;
    case Router:
        if(GetLocalIp(AF_INET6, &addr.sin6_addr))
            return;
    }
    throw std::runtime_error("Failed to intialized address");
}

const sockaddr *IPv6Address::GetSockAddr() const
{
    return reinterpret_cast<const sockaddr *>(&addr);
}

size_t IPv6Address::GetSize() const
{
    return sizeof(addr);
}

std::unique_ptr<IPAddress> IPAddress::Create(const char *arg, u_short port) {
    using RetType = std::unique_ptr<IPAddress>;
    if (arg == nullptr)
        // Default to IPv4
        return RetType(new IPv4Address(Remote, port));
    // Resolve as IPv4 presentation
    in_addr addr4 = {};
    if(inet_pton(AF_INET, arg, &addr4) == 1)
        return RetType(new IPv4Address(addr4.s_addr, port));
    // Resolve as IPv6 presentation
    in6_addr addr6 = {};
    if(inet_pton(AF_INET6, arg, &addr6) == 1)
        return RetType(new IPv6Address(addr6.s6_addr, port));
    // Resolve as address
    int family = AF_UNSPEC;
    char address[16];
    ResolveName(arg, family, &address);
    switch (family)
    {
    case AF_INET:
        memcpy(&addr4, address, sizeof(in_addr));
        return RetType(new IPv4Address(addr4.s_addr, port));
    case AF_INET6:
        memcpy(&addr6, address, sizeof(in6_addr));
        return RetType(new IPv6Address(addr6.s6_addr, port));
    }
    return std::unique_ptr<IPAddress>(nullptr);
}