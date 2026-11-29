#pragma once
#include <cstdint>

// WEXP: opt-in Cap LoRa-1262 switch policy. M5Stack pin map and PI4IOE5V6408
// register map; inspired by upstream ESP32-Bit-Pirate PR #200.
namespace wexp_cap {
constexpr uint8_t addr=0x43, id=0x01, dir=0x03, out=0x05, hiz=0x07, p0=1;
inline bool matches(uint8_t sck,uint8_t miso,uint8_t mosi,uint8_t cs,
                    uint8_t rst,uint8_t busy,uint8_t irq) {
    return sck==40 && miso==39 && mosi==14 && cs==5 &&
           rst==3 && busy==6 && irq==4;
}
template<class Bus> bool identify(Bus& b) {
    uint8_t v=0;
    return b.read(id,v) && (v&0xf0)==0xa0;
}
template<class Bus> bool setBit(Bus& b,uint8_t reg,bool high) {
    uint8_t old=0, actual=0;
    if(!b.read(reg,old)) return false;
    const uint8_t next=static_cast<uint8_t>(high ? old|p0 : old&~p0);
    if(next!=old && !b.write(reg,next)) return false;
    return b.read(reg,actual) && actual==next;
}
template<class Bus> bool drive(Bus& b,bool on) {
    return setBit(b,out,on) && setBit(b,dir,true) && setBit(b,hiz,false);
}
enum class State { Idle, Enabled, CleanupPending };
enum class Result { Ok, IdentityFailed, SwitchFailed, CleanupUnverified };
class Switch {
    State state_=State::Idle;
public:
    State state() const { return state_; }
    template<class Bus> bool disable(Bus& b) {
        if(state_==State::Idle) return true;
        if(!identify(b) || !drive(b,false)) {
            state_=State::CleanupPending;
            return false;
        }
        state_=State::Idle;
        return true;
    }
    template<class Bus> Result enable(Bus& b) {
        if(state_!=State::Idle && !disable(b)) return Result::CleanupUnverified;
        if(!identify(b)) return Result::IdentityFailed;
        state_=State::CleanupPending;
        if(!drive(b,true))
            return disable(b) ? Result::SwitchFailed : Result::CleanupUnverified;
        state_=State::Enabled;
        return Result::Ok;
    }
};
}
