#pragma once
#include <iostream>

template <typename TChar, typename Traits = std::char_traits<TChar>>
class Logger
{
private:
    std::basic_ostream<TChar, Traits>* ostream;
public:
    Logger() : ostream(nullptr) { }
    Logger(std::basic_ostream<TChar, Traits>& os) : ostream(&os) { }
    Logger(std::basic_iostream<TChar, Traits>& ios) : ostream(&ios) { }
    template <typename T, typename = decltype(*ostream << std::declval<T>())>
    Logger& operator <<(T object) {
        if(ostream == nullptr)
            return *this;
        if(ostream->fail())
            throw std::ios_base::failure("ostream failed!");
        *ostream << object;
        return *this;
    }
    std::basic_ostream<TChar, Traits>* out() { return ostream; }
    void out(std::basic_ostream<TChar, Traits>& os) { ostream = &os; }
};

static Logger<char> logger;