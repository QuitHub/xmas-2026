// Synthetic protocol fixtures only.
#include "../firmware/ChristmasWhackAMole/Internet.h"
#include <cassert>
#include <iostream>

int main() {
    Internet saved{}, input{};
    assert(saved.valid());
    assert(saved.change("save",input));
    strcpy(input.key,"A-1234");
    assert(saved.change("save",input));
    strcpy(input.key,"A-ABCDEFGHIJKLMNOPQRSTUVWXYZ");
    assert(!saved.change("save",input) && !saved.enabled);
    input={};
    strcpy(input.ssid,"two + three & four");
    assert(saved.change("save",input));
    strcpy(input.password,"example only");
    assert(!saved.change("save",input) && saved.enabled);
    assert(!saved.change("local",{}) && !saved.enabled && *saved.ssid);
    assert(!saved.change("save",{}) && saved.enabled);
    assert(!saved.change("forget",{}) && *saved.key && !*saved.ssid && !*saved.password);
    assert(!saved.change("erase",{}) && !*saved.key);
    assert(saved.change("unknown",{}));
    saved.ssid[32]='x';
    assert(!saved.valid());

    Packet p,out;
    p.stage=Packet::Match; p.life=2; p.turn=713; p.hits=255;
    p.match=0x12345678; p.nonce=0xabcdef01;
    uint8_t encoded[Wire::size]{};
    Wire::encode(encoded,p,10000);
    assert(Wire::decode(encoded,sizeof encoded,10001,out));
    assert(out.match==p.match && out.nonce==p.nonce && out.turn==713 && out.hits==255);
    assert(out.life==2 && out.kind==Packet::State && out.stage==Packet::Match);
    for(unsigned n=0;n<Wire::size;n++) assert(!Wire::decode(encoded,n,10000,out));
    assert(!Wire::decode(encoded,Wire::size+1,10000,out));
    for(unsigned t : {9997u,10003u}) assert(!Wire::decode(encoded,sizeof encoded,t,out));
    for(unsigned i=0;i<=4;i++) {
        const auto old=encoded[i]; encoded[i]=255;
        assert(!Wire::decode(encoded,sizeof encoded,10000,out));
        encoded[i]=old;
    }
    p.stage=Packet::Ready;
    Wire::encode(encoded,p,10000);
    assert(!Wire::decode(encoded,sizeof encoded,10000,out));
    std::cout << "Network settings and packet checks passed\n";
}
