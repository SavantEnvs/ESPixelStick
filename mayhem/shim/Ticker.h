#pragma once
#include <Arduino.h>
class Ticker {
public:
    template <typename... A> void attach(A...) {}
    template <typename... A> void attach_ms(A...) {}
    template <typename... A> void once(A...) {}
    template <typename... A> void once_ms(A...) {}
    void detach() {}
    bool active() { return false; }
};
