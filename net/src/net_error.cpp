#include <net_error.h>

_format_error FormatError(int code) { return {code}; }
_format_error FormatError(long code) { return {static_cast<int>(code)}; }