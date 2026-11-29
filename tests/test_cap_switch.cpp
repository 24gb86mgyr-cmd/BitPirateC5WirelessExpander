#include "WexpCapSwitch.h"
#include <array>
#include <cassert>
#include <cstdio>
using namespace wexp_cap;
struct Mock {
    std::array<uint8_t,256> r{};
    int calls=0, writes=0, failAt=-1, failFrom=-1;
    bool corrupt=false;
    Mock(){r[id]=0xa2;r[dir]=0x42;r[out]=0x54;r[hiz]=0xf1;}
    bool fail(){++calls;return calls==failAt||(failFrom>=0&&calls>=failFrom);}
    bool read(uint8_t k,uint8_t& v){if(fail())return false;v=r[k];return true;}
    bool write(uint8_t k,uint8_t v){
        assert(k==dir||k==out||k==hiz);++writes;
        if(fail())return false;
        r[k]=corrupt?static_cast<uint8_t>(v^1):v;return true;
    }
};
int main(){
    assert(matches(40,39,14,5,3,6,4));
    assert(!matches(40,39,14,12,3,6,4));
    {Mock b;Switch s;assert(s.enable(b)==Result::Ok);
     assert(b.r[dir]==0x43&&b.r[out]==0x55&&b.r[hiz]==0xf0);
     assert(s.disable(b)&&b.r[out]==0x54&&s.state()==State::Idle);
     int n=b.calls;assert(s.disable(b)&&b.calls==n);}
    {Mock b;Switch s;b.r[id]=0x50;assert(s.enable(b)==Result::IdentityFailed&&b.writes==0);}
    {Mock b;Switch s;b.failAt=1;assert(s.enable(b)==Result::IdentityFailed&&b.writes==0);}
    for(int n=2;n<=10;++n){
        Mock b;Switch s;b.failAt=n;
        assert(s.enable(b)==Result::SwitchFailed);
        assert(s.state()==State::Idle&&!(b.r[out]&p0));
        assert((b.r[dir]&0xfe)==0x42&&(b.r[out]&0xfe)==0x54&&(b.r[hiz]&0xfe)==0xf0);
    }
    {Mock b;Switch s;b.failFrom=4;assert(s.enable(b)==Result::CleanupUnverified);
     assert(s.state()==State::CleanupPending&&s.enable(b)==Result::CleanupUnverified);
     b.failFrom=-1;assert(s.disable(b)&&s.enable(b)==Result::Ok&&s.disable(b));}
    {Mock b;Switch s;b.corrupt=true;assert(s.enable(b)!=Result::Ok);}
    {Mock b;Switch s;assert(s.enable(b)==Result::Ok);b.failFrom=b.calls+1;
     assert(!s.disable(b)&&s.state()==State::CleanupPending);
     b.failFrom=-1;assert(s.disable(b)&&s.state()==State::Idle);}
    std::puts("PASS: Cap switch policy and fault injection");
}
