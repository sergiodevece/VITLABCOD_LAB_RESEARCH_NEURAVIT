#include "Engine.h"
#include "Presets.h"
#include "Space.h"
#include <iostream>
#include <fstream>
#include <cmath>

int main(int argc, char** argv) {
    if (argc!=2) return 1;
    std::ofstream out(argv[1],std::ios::binary);
    if(!out) return 2;
    constexpr int sr=48000;
    auto p=nv::fromPreset(10);
    p.space=100;
    p.bloom=true;
    nv::Engine engine;
    nv::Space room;
    engine.prepare(sr);
    room.prepare(sr);
    engine.seed(1707);
    engine.update(p,72);
    room.update(p);
    room.gate(true);
    engine.noteOn(60,.86f);
    int lastReply=0,steps=0;
    for(int i=0;i<60*sr;++i) {
        if(i==2*sr) { engine.noteOff(60); room.gate(false,false); }
        if(i==35*sr) { p.bloom=false; engine.update(p,72); room.update(p); }
        const auto v=engine.tick();
        if (engine.reply() && engine.reply()!=lastReply) {
            lastReply=engine.reply();
            ++steps;
            std::cout << i/double(sr) << " s   " << lastReply << "/528" << std::endl;
        }
        float frame[2];
        room.tick(v.manual,v.pad,v.left,v.right,frame[0],frame[1]);
        if(!std::isfinite(frame[0])||!std::isfinite(frame[1])) return 3;
        out.write(reinterpret_cast<const char*>(frame),sizeof(frame));
    }
    out.close();
    return steps==9 && out ? 0 : 4;
}
