#pragma once
#include <iostream>
#include "net_def.h"

struct _format_error { int code; };

_format_error FormatError(long code);
_format_error FormatError(int code);

template <typename TChar, typename Traits, typename Terr>
inline auto operator<<(std::basic_ostream<TChar, Traits>& os, Terr&& e)
-> typename std::enable_if<
    std::is_same<_format_error,
    typename std::decay<Terr>::type>::value,
std::basic_ostream<TChar, Traits>&>::type {
#ifdef YNX_NET_WIN
    LPSTR message = nullptr;
    int bytes = FormatMessage(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        e.code,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        reinterpret_cast<LPTSTR>(&message),
        0,
        nullptr);
    if (bytes != 0);
        os << message;
    LocalFree(message);
#elif defined(YNX_NET_LNX)
    const char* message = strerror(e.code);
    os << message;
#endif
    return os;
}