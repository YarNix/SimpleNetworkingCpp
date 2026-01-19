#if !defined(YNX_NET_WIN) && !defined(YNX_NET_LNX)
#if defined(_WIN32) || defined(__WIN32__) || defined(_WIN64)
    #define YNX_NET_WIN
    // Headers
    #define WIN32_LEAN_AND_MEAN
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    
    // Socket specific
    typedef SOCKET HSOCKET;
    #define pollsocket WSAPoll
    // Error Handle
    #define NET_GET_ERROR WSAGetLastError()
    #define NET_SET_ERROTR(code) WSASetLastError(code)
    // Error codes
    #define NET_AF_NOSUPPORT WSAEAFNOSUPPORT
    #define NET_EWOULDBLOCK WSAEWOULDBLOCK
#elif defined(linux) || defined(__linux) || defined(__linux__)
    #define YNX_NET_LNX
    // Headers
    #include <stdlib.h>
    #include <string.h> 
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <sys/ioctl.h>
    #include <poll.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    // Socket specific
    typedef int HSOCKET;
    #define INVALID_SOCKET -1
    #define closesocket close
    #define ioctlsocket ioctl
    #define pollsocket poll
    
    // Error Handle
    #define NET_GET_ERROR errno
    #define NET_SET_ERROTR(code) errno = code
    // Error codes
    #define NOERROR 0
    #define SOCKET_ERROR -1
    #define NET_AF_NOSUPPORT EAFNOSUPPORT
    #define NET_EWOULDBLOCK EWOULDBLOCK
    // Extensions
    #ifndef IN6_SET_ADDR_UNSPECIFIED
        #define IN6_SET_ADDR_UNSPECIFIED(a) { \
            (a)->s6_addr32[0] = 0; \
            (a)->s6_addr32[1] = 0; \
            (a)->s6_addr32[2] = 0; \
            (a)->s6_addr32[3] = 0; \
        }
        #define IN6_SET_ADDR_LOOPBACK(a) { \
            (a)->s6_addr32[0] = 0; \
            (a)->s6_addr32[1] = 0; \
            (a)->s6_addr32[2] = 0; \
            (a)->s6_addr32[3] = htonl (1); \
        }
    #endif
#endif // os specific code
    #include <logger.hpp>
    // #include "socket.h"
    // #include "networking.h"
    // #include "address.h"
    // #include "packet.h"
#endif // include once