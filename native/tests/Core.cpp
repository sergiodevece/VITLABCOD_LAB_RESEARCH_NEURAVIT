// Standalone regression tests for the native ports. Assertions stay on in Release.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "Presets.h"
#include "Space.h"
#include "Engine.h"
#include <iostream>
#include <cassert>
#include <chrono>
#include <random>
#include <set>
#include <cstdlib>
using namespace nv;
using namespace std;
void chk(const Signals& s) {
    for(float x:{s.manual,s.pad,s.left,s.right}) {assert(isfinite(x));assert(abs(x)<100);}
}
void run(Engine& e,int n) {
    for(int i=0;i<n;++i) chk(e.tick());
}
static void test(int sr, int bpm) {
    Engine e;
    e.prepare(sr);
    Params p;
    p.bloom=true;p.detune=6.5f;p.attack=.02;p.space=100;p.wave=3;
    e.update(p,bpm);
    e.noteOn(60,.86);
    assert(e.lastKey()==60); assert(e.held(60));assert(e.sounding());assert(e.heldMask(58)==4);
    run(e,sr/10);
    e.noteOff(60); assert(e.layers()==1);assert(e.lastKey()==-1);assert(!e.held(60));assert(!e.sounding()); assert(e.heldMask(58)==0);
    int n=int(round(sr*240./bpm));
    run(e,n);
    if(e.reply()!=0) cerr<<"too early "<<sr<<' '<<bpm<<' '<<e.reply()<<endl;
    chk(e.tick());
    if(!e.reply()) cerr<<"too late "<<sr<<' '<<bpm<<endl;
    assert(e.reply()!=528); run(e,1); assert(e.reply()!=0);
    p.bloom=false;
    e.update(p,bpm); assert(e.layers()==0);assert(e.reply()==0);
    auto tail=e.tick();chk(tail);assert(abs(tail.pad)+abs(tail.left)>0);
    e.reset(); auto s=e.tick(); assert(!s.manual&&!s.left&&!s.right&&!s.pad);
}
static void behavior(){
    Engine e; e.prepare(8000);
    Params p; p.bloom=true;p.hold=true;
    e.update(p,240);
    auto step=[&](int n){ e.noteOn(n,.9); e.noteOff(n); };
    step(60);step(64);step(67); assert(e.layers()==0);assert(e.sounding()); assert(e.heldMask(60)==145);
    p.hold=false;e.update(p,240);assert(e.layers()==1);assert(!e.sounding());
    auto check=[&](set<int> todo){
        int n=(int)todo.size();
        for(int i=0;i<n;++i){
            run(e,i?8000:8001);
            int k=e.reply(); assert(todo.erase(k));
        }
    };
    check({4,7,11,12});
    step(132); assert(e.layers()==2);
    check({174,285,396,417,528,639,741,852,963});
    assert(e.replyHz()==e.reply());
    e.undo();assert(e.layers()==1); e.replaceNext(true);assert(e.replacing());step(65);
    assert(e.layers()==1);assert(!e.replacing());step(68);assert(e.layers()==2);
    e.stop();e.update(p,240);step(46);assert(e.layers()==0);
    p.bloom=false;e.update(p,240);p.bloom=true;e.update(p,240);step(46);assert(e.layers()==1);
    for(int i=0;i<10;i++) e.noteOn(i,.7);
    assert(e.heldMask(0)==1020);
    for(int i=0;i<10;i++) e.noteOff(i);
    assert(e.layers()==2);
}
void randomPlay() {
    Engine e; e.prepare(11025); mt19937 gen(1337);
    Params p; p.bloom=true;p.detune=9.f;p.attack=.005;p.release=.04;p.space=99;
    for(int i=0;i<20000;i++){
        auto action=gen()%300;
        if(action<5) e.reset();
        else if(action<25) p.bloom=!p.bloom;
        else if(action<30) e.stop();
        else if(action<45) e.undo();
        else if(action<55) e.replaceNext(true);
        else if(action<70) p.hold=!p.hold;
        else if(action<80) e.clearManual();
        else if(action<145) {int k=gen()%137; e.noteOn(k,.86); e.noteOff(k);}
        else if(action<210) {e.noteOn(gen()%137,.75);}
        else e.noteOff(gen()%137);
        p.tuning=320+gen()%150;p.bright=120+gen()%15881;p.detune=gen()%16;p.wave=gen()%5;p.pan=gen()%6;p.depth=gen()%91;p.rate=gen()%61;
        e.update(p,30+gen()%211); run(e,64);
    }
}
static void releases(int rate) {
    Engine engine;
    Space space;
    engine.prepare(rate);
    space.prepare(rate);
    Params p=fromPreset(10);
    p.space=100; p.bloom=true;
    engine.update(p,72); space.update(p);
    engine.noteOn(60,.86f); space.gate(true);
    float peak=0, tail=0, late=0, side=0;
    for(int i=0;i<rate*16;++i) {
        if(i==rate*2) { engine.noteOff(60); space.gate(false,false); }
        if(i==rate*6) {
            assert(engine.layers()==1 && engine.reply()>0);
            p.bloom=false; engine.update(p,72); space.update(p);
            assert(engine.layers()==0);
        }
        auto s=engine.tick();
        float l=0,r=0;
        space.tick(s.manual,s.pad,s.left,s.right,l,r);
        assert(isfinite(l)&&isfinite(r));
        float a=max(abs(l),abs(r));
        peak=max(peak,a);
        side=max(side,abs(l-r));
        if(i>=rate*7 && i<rate*8) tail=max(tail,a);
        if(i>=rate*15) late=max(late,a);
    }
    assert(peak>.005f && peak<=.98001f && side>.0001f && tail>.0001f && late<tail);
    engine.reset(); space.reset();
    for(int j=0;j<rate;++j) {
        auto s=engine.tick();
        float l,r;
        space.tick(s.manual,s.pad,s.left,s.right,l,r);
        assert(l==0 && r==0);
    }
    cout<<"PASS space, STOP and reset at "<<rate<<" Hz. Peak "<<peak<<", tail "<<tail<<", late "<<late<<endl;
}
static void stackTest(){
    Engine e; e.prepare(48000);
    auto p=fromPreset(10); p.bloom=true; p.space=100; p.detune=15;
    for(int k=0;k<32;++k){
        p.pan=k%6;
        e.update(p,120);
        for(int i=0;i<8;++i) e.noteOn(24+k+i,.85f);
        run(e,64);
        for(int i=0;i<8;++i) e.noteOff(24+k+i);
        assert(e.layers()==min(16,k+1));
    }
    run(e,48000*3);
    e.undo(); assert(e.layers()==15);
    cout<<"PASS 32 captures, 8 keys each, 16 rolling layers and undo"<<endl;
}
int main() {
    behavior(); randomPlay();
    cout<<"PASS hold, harmony, 9 solo ratios, stop, replace and 20000 random events"<<endl;
    for(int sr:{44100,48000,88200,96000,192000}) for(int bpm:{30,72,120,240}) test(sr,bpm);
    cout<<"PASS 20 tempo/rate combinations"<<endl;
    stackTest();
    for(int sr:{44100,48000,96000}) releases(sr);
}
