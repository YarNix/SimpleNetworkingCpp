#pragma once
#include <memory>
#include "net_def.h"

class Packet{
    virtual const char* GetData() = 0;
    virtual size_t GetLength() = 0;
    virtual void SetData(char* data, size_t length) = 0;
};