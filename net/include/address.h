#pragma once
#include <memory>
#include "net_def.h"
#include "net_error.h"

typedef int IPVersion;

enum AddressType { LoopBack, Router, Remote };

class IPAddress{
    public:
    virtual const sockaddr* GetSockAddr() const = 0;
    virtual size_t GetSize() const = 0;
    static std::unique_ptr<IPAddress> Create(const char* arg, u_short port);
};

enum IPAddressType { Unspec, IPv4, IPv6 };

class IPv4Address : public IPAddress {
    sockaddr_in addr;
    public:
    IPv4Address(u_long address, u_short port);
    IPv4Address(AddressType type, u_short port);
    const sockaddr* GetSockAddr() const;
    size_t GetSize() const;
};

class IPv6Address : public IPAddress {
    sockaddr_in6 addr;
    public:
    IPv6Address(u_char address[16], u_short port);
    IPv6Address(AddressType type, u_short port);
    const sockaddr* GetSockAddr() const;
    size_t GetSize() const;
};