#pragma once

// NEURAVIT Polar 01.7 · native voice, BLOOM and arpeggiator engine.
// All memory for waveforms, oscillators and delay lines is reserved at prepare().
// The host supplies tempo, sample offsets and parameter snapshots. No wall clock.
#include "Model.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace nv {
struct Signals { float manual{}, pad{}, left{}, right{}; };

class Engine {
    static constexpr double tau = 6.2831853071795864769;
    static constexpr int maxKeys=8, maxLayers=16, size=4096, pool=48;
    inline static constexpr int tones[9]={174,285,396,417,528,639,741,852,963};
    static constexpr int firstPad=128;
    using Table=std::array<float,size+1>;
    // Keep a partial-limited copy of each timbre for high notes. The last two
    // are the soft and glass colours of the slowly moving overtone voices.
    inline static constexpr int partials[]={1,9,11,20,8,6,6};
    inline static constexpr double harmonic[7][20]={
        {1},{1,.36,.19,.09,.05,.034,.027,.014,.01},
        {1,.035,.28,.05,.025,.02,.15,.035,.012,.02,.045},
        {1,.5,.34,.25,.2,.17,.14,.12,.1,.09,.083,.05,.06,.05,.04,.04,.03,.025,.02,.015},
        {1,.63,.03,.33,.06,.05,.02,.19},
        {1,.21,.095,.047,.016,.009},{1,.044,.135,.018,.006,.034}
    };
    int waveOffset[7]{};
    std::vector<Table> waves;
    Table replyEnvelope{};
    void buildTables() {
        int count=1; // index 0 is silence
        for(int w=0;w<7;++w) { waveOffset[w]=count-1; count+=partials[w]; }
        waves.assign(count,Table{});
        for(int w=0;w<7;++w) {
            double peak=0;
            for(int j=0;j<size;++j) {
                double sum=0;
                for(int h=1;h<=partials[w];++h) {
                    sum+=harmonic[w][h-1]*std::sin(tau*j*h/size);
                    waves[waveOffset[w]+h][j]=float(sum);
                }
                peak=std::max(peak,std::abs(sum));
            }
            for(int h=1;h<=partials[w];++h)
                for(auto& x:waves[waveOffset[w]+h]) x=float(x/peak);
        }
        for(int j=0;j<=size;++j) {
            const double x=j/1024.;
            replyEnvelope[j]=float(1.19*(1-std::exp(-x/.059))*std::exp(-x/1.29)*std::min(1.,(4-x)*1.8));
        }
    }
    int table(int wave, double hz) const noexcept {
        const int n=std::min(partials[wave],int(.48*sr/hz));
        return n>0?waveOffset[wave]+n:0;
    }
    static double lookup(const Table& a, double p) noexcept {
        const double t=p*size;
        const int index=int(t);
        return a[index]+(t-index)*(a[index+1]-a[index]);
    }
    double sine(double p) const noexcept { return lookup(waves[1],p); }
    static void advance(double& phase, double inc) noexcept {
        phase+=inc;
        if(phase>=1.) phase-=1.;
    }
    static float bounded(float v,float lo,float hi,float fallback) noexcept {
        return std::isfinite(v)?std::clamp(v,lo,hi):fallback;
    }
    static uint32_t next(uint32_t& x) noexcept {
        x^=x<<13; x^=x>>17; x^=x<<5; return x;
    }
    uint32_t rng=0xf7a49183u;
    double random01() noexcept { return next(rng)*(1./4294967296.); }
    double spread(double a,double b) noexcept {return a+(b-a)*random01();}
    double glide(double seconds) const noexcept {return 1.-std::exp(-1./(sr*seconds));}

    struct Coefficients {
        double b{},a1{},a2{};
        void move(const Coefficients& target,double speed) noexcept {
            b+=(target.b-b)*speed; a1+=(target.a1-a1)*speed; a2+=(target.a2-a2)*speed;
        }
    };
    Coefficients brightness() const noexcept {
        const double w=tau*std::min(.45,double(cfg.bright)/sr);
        const double a=std::sin(w)/(2.*.9120108393559098); // Web Audio Q -0.8 dB
        const double c=std::cos(w);
        return {(.5-.5*c)/(1+a),-2*c/(1+a),(1-a)/(1+a)};
    }
    struct LowPass {
        double x1{},x2{},y1{},y2{};
        double tick(double x,const Coefficients& c) noexcept {
            double y=c.b*(x+2*x1+x2)-c.a1*y1-c.a2*y2;
            if(std::abs(y)<1.e-25) y=0;
            x2=x1; x1=x; y2=y1; y1=y; return y;
        }
    };
    enum State { idle, down, sustained, waiting, fading };
    struct Voice {
        int midi{},wave{},index{};
        State state=idle;
        bool selected=false;
        uint64_t serial{};
        double hz{},level{},p{},q{},inc{},amplitude{},attackStep{},decay{};
        double tick(const Engine& e) noexcept {
            if(state==fading) {
                amplitude*=decay;
                if(amplitude<=.000001) {state=idle; return 0.;}
            } else amplitude=std::min(level,amplitude+attackStep);
            const auto& t=e.waves[index];
            const double y=amplitude*(lookup(t,p)+e.twin*lookup(t,q));
            advance(p,inc); advance(q,inc*e.tuningRatio);
            return y;
        }
        void release(double seconds,double rate) noexcept {
            selected=false; state=fading;
            decay=std::pow(.000001/std::max(.000001,amplitude),1./(rate*seconds));
        }
    };
    struct EchoVoice { int index{}; double phase{},inc{},gain{}; };
    struct Overtone {int index{}; double phase{},inc{},weight{},ratio=1.,gain{},slope{};};
    struct Layer {
        bool active{},retiring{};
        int count{},deck[9]{},deckSize{},left{},last{},modCount{},remaining{},endFade{};
        uint32_t seed{};
        Voice voices[maxKeys]{};
        EchoVoice echoes[maxKeys]{};
        Overtone harmonics[3]{};
        Coefficients shade{};
        LowPass low{};
        double speed[6]{},phase[6]{},breath{},targetTrim=1.,trim=1.,blend{},dry{},glow{};
        double age{},replyCut{},replyLow{},replyFade=1.,gate=1.,decay{},quickDecay{};
        void release(double sec,double rate) noexcept {
            const int duration=std::max(1,int(rate*sec));
            if(retiring && remaining<=duration) return;
            retiring=true; remaining=duration; endFade=int(.14*duration);
            decay=std::exp(-5.5/duration); quickDecay=std::exp(-1./(.018*duration));
        }
    };
    // DOM key identity becomes a single MIDI pitch per held key. Released
    // candidates remain audible until the last finger of the chord comes up.
    Voice keys[40]{};
    uint64_t serial{};
    Layer stack[pool]{};
    int order[maxLayers]{},nLayers{};
    bool armed{},substitute{},initial=true;
    Params cfg{};
    double sr=48000.,beats{},tempo=72.,handoff{},trimming{},glowing{},fadingReply{},smoothing{},shifting{};
    double pace=1.,phaseAM{},speedAM{},am{},twin{},tuningRatio=1.,targetRatio=1.,targetAM{};
    LowPass manualLow{};
    Coefficients colour{},colourGoal{};

    int activeKeys() const noexcept {
        int n=0;
        for(const auto& v:keys) n+=v.state==down||v.state==sustained;
        return n;
    }
    bool pending() const noexcept {
        for(const auto& v:keys) if(v.selected) return true;
        return false;
    }
    void drop() noexcept {
        for(auto& v:keys) {
            if(v.state==waiting) v.release(cfg.release,sr);
            v.selected=false;
        }
    }
    void collect() noexcept {
        if(!armed) return;
        int n=0;
        for(const auto& v:keys) n+=v.selected;
        if(activeKeys()<n) return;
        drop();
        for(auto& v:keys) v.selected=v.state==down||v.state==sustained;
    }
    void letGo(Voice& v) noexcept {
        if(armed && v.selected) v.state=waiting;
        else v.release(cfg.release,sr);
    }
    void plan(Layer& l) noexcept {
        if(l.count==1) {
            std::copy(tones,tones+9,l.deck); l.deckSize=9; return;
        }
        bool notes[12]{};
        for(int i=0;i<l.count;++i) {
            const int id=l.voices[i].midi;
            if(id<firstPad) notes[id%12]=true;
        }
        int best=0;
        l.deck[0]=12; l.deckSize=1;
        for(int i=0;i<l.count;++i) {
            const int id=l.voices[i].midi;
            if(id>=firstPad) continue;
            const auto has=[&](int k) {return notes[(id+k)%12];};
            const int third=has(4)?4:has(3)?3:0;
            const int fifth=has(7)?7:third==3&&has(6)?6:third==4&&has(8)?8:0;
            const int seventh=has(11)?11:has(10)?10:third==3&&fifth==6&&has(9)?9:0;
            const int score=third&&fifth?12+(seventh?5:0)+(fifth==7?1:0):
                            third?5+(seventh?4:0):fifth?4+(seventh?2:0):seventh?1:0;
            if(score<=best) continue;
            best=score; l.deckSize=0;
            if(third) l.deck[l.deckSize++]=third;
            if(fifth||third) l.deck[l.deckSize++]=fifth?fifth:7;
            if(seventh||third) l.deck[l.deckSize++]=seventh?seventh:third==4?11:10;
            l.deck[l.deckSize++]=12;
        }
    }
    void triggerReply(Layer& l) noexcept {
        if(!l.left) l.left=l.deckSize;
        const double r=next(l.seed)*(1./4294967296.);
        int k=int(r*l.left);
        if(l.count==1 && l.left==l.deckSize) {
            int skip=0;
            while(skip<l.left && l.deck[skip]!=(l.last?l.last:528)) ++skip;
            k=int(r*(l.left-1)); if(k>=skip) ++k;
        } else if(l.left>1 && l.deck[k]==l.last) k=(k+1)%l.left;
        l.last=l.deck[k];
        std::swap(l.deck[k],l.deck[--l.left]);
        const double ratio=l.count==1?l.last/528.:std::exp2(l.last/12.);
        const double trim=.71/std::sqrt(1.+.36*(nLayers-1));
        for(int i=0;i<l.count;++i) {
            const auto& v=l.voices[i];
            const double hz=v.hz*ratio;
            const int wave=hz*partials[v.wave]<.48*sr?v.wave:0;
            l.echoes[i]={waveOffset[wave]+partials[wave],0.,hz<.49*sr?hz/sr:0.,hz<.49*sr?trim*v.level:0.};
        }
    }
    double replySample(Layer& l) noexcept {
        if(l.age>=4.-1.e-10) {
            if(l.retiring) {l.last=0; return 0.;}
            l.age=std::max(0.,l.age-4.); triggerReply(l);
        }
        const double clock=l.age*.25;
        l.age+=beats;
        if(!l.last) return 0.;
        double sum=0.;
        for(int i=0;i<l.count;++i) {
            auto& v=l.echoes[i];
            sum+=v.gain*lookup(waves[v.index],v.phase);
            advance(v.phase,v.inc);
        }
        l.replyLow+=l.replyCut*(sum*lookup(replyEnvelope,clock)-l.replyLow);
        if(l.retiring) {
            l.replyFade-=fadingReply;
            if(l.replyFade<=0.) {l.last=0; return 0.;}
        }
        return l.replyLow*l.replyFade;
    }
    void initialiseLayer(Layer& l) noexcept {
        l.active=true; l.seed=next(rng);
        const double space=.01*cfg.space;
        l.dry=1.-.32*space*space;
        l.shade=colourGoal; l.replyCut=1.-std::exp(-tau*cfg.bright/sr);
        plan(l);
        l.speed[0]=spread(.014,.036); l.speed[1]=spread(.027,.071); l.speed[2]=spread(.008,.015);
        l.speed[3]=spread(.043,.106); l.speed[4]=spread(.074,.155); l.speed[5]=spread(.057,.104);
        const int anchor=int(random01()*l.count);
        for(int i=0;i<3;++i) {
            auto& h=l.harmonics[i];
            const auto& v=l.voices[(anchor+i)%l.count];
            double hz=v.hz*(i==0?2.:i==1?4.:3.);
            while(hz>(i==2?1720.:2150.)) hz*=.5;
            while(hz<(i==2?220.:112.)) hz*=2.;
            h.index=table(i?6:5,hz);
            h.inc=hz/sr;
            h.weight=(i==2?.22:i?.33:.47)*std::clamp(v.level/.168,.20,1.08)
                      *std::min(1.,(i==2?930.:1150.)/hz)*.219*std::sqrt(2.)*.68;
        }
    }
    // Six slow oscillators per layer. Interpolate the curved envelopes between
    // 32-sample control points. Audio phases stay independent of host block size.
    void moveLayer(Layer& l) noexcept {
        constexpr int interval=32;
        double m[6]{};
        for(int i=0;i<6;++i) m[i]=sine(l.phase[i]);
        for(int i=0;i<6;++i) advance(l.phase[i],(pace*l.speed[i]+(i==1?.008*m[2]:0.))*interval/sr);
        l.breath=m[1];
        for(int i=0;i<3;++i) {
            auto& h=l.harmonics[i];
            const double z=.72*m[3+i]+(i==1?m[2]:i==0?-m[1]:m[1])*.28;
            const double envelope=i==2?std::exp(-65*(z-.68)*(z-.68)):
                                       std::pow(std::max(0.,.5+.5*z),i?6.8:2.6);
            h.slope=(envelope*h.weight-h.gain)/interval;
            if(i!=2) h.ratio=std::exp2(m[0]*(i?-3.1:1.55)/1200.);
        }
        l.modCount=interval;
    }
    double renderLayer(Layer& l,double& manual) noexcept {
        if(l.modCount==0) moveLayer(l);
        --l.modCount;
        double chord=0.,harmonics=0.;
        for(int i=0;i<l.count;++i) chord+=l.voices[i].tick(*this);
        for(auto& h:l.harmonics) {
            harmonics+=h.gain*lookup(waves[h.index],h.phase);
            advance(h.phase,h.inc*h.ratio); h.gain+=h.slope;
        }
        l.glow+=(1.-l.glow)*glowing;
        l.trim+=(l.targetTrim-l.trim)*trimming;
        const double pad=l.low.tick(chord,l.shade)*l.blend*l.dry+harmonics*l.glow;
        if(l.blend<1.) {
            manual+=chord*(1.-l.blend)*l.gate;
            l.blend=std::min(1.,l.blend+handoff);
        }
        if(l.retiring) {
            l.gate*=l.remaining>l.endFade?l.decay:l.quickDecay;
            if(--l.remaining==0) l.active=false;
        }
        return pad*(l.trim+.034*l.breath)*l.gate+replySample(l);
    }

    struct Bounce {
        double left{},right{};
        uint64_t epoch{};
    };
    struct Pluck {
        double env{},attack{},p{},q{},hz{},inc{},decay{},gain{};
        bool flip{};
    };
    struct Cloud {
        // A nonzero epoch denotes a sounding cloud. Epoch changes invalidate
        // old delay cells in O(1), even on panic or a new transport position.
        uint64_t epoch{},step{};
        int count{},left{},cursor{},pan{},lag{},tail{};
        double bank[maxLayers*maxKeys*4]{};
        int bag[maxLayers*maxKeys*4]{};
        Pluck voices[16]{};
        double last{},phase{},pulse{},speed{},targetSpeed{},tick{};
        double mix{},targetMix{},halo=1.,ratio=1.,ratioGoal=1.,copy{},copyGoal{};
        double toneL{},toneR{};
        bool closed=false;
    };
    Cloud clouds[3]{};
    std::vector<Bounce> ring[3];
    int current=-1,ringSize{};
    uint64_t epoch{};
    double smoothArp{},darken{},pluckAttack{};
    void syncCloud(Cloud& c) noexcept {
        c.tick=beats; c.pan=std::clamp(cfg.pan,0,5);
        c.targetSpeed=beats*(1<<c.pan)/4.;
        c.lag=std::clamp(int(std::round(90.*sr/tempo)),1,ringSize-1);
        const double x=std::clamp((cfg.space-26.)/74.,0.,1.);
        c.targetMix=.65*x*x*(3.-2.*x); c.ratioGoal=targetRatio;
        c.copyGoal=cfg.detune>0.f?.29:0.;
    }
    void startCloud() noexcept {
        int slot=0;
        for(int i=1;i<3;++i) if(clouds[i].epoch<clouds[slot].epoch) slot=i;
        current=slot;
        auto& c=clouds[slot];
        c=Cloud{}; c.epoch=++epoch;
        syncCloud(c); c.speed=c.targetSpeed;
    }
    void rebuild() noexcept {
        // Fold the played frequencies into a shared octave, retaining exact
        // non-tempered pad frequencies before generating four registers.
        if(!nLayers) return;
        if(current<0) startCloud();
        auto& c=clouds[current];
        double base=1.e6;
        for(int i=0;i<nLayers;++i) {
            auto& l=stack[order[i]];
            l.targetTrim=1./std::sqrt(1.+(nLayers-i-1)*1.35);
            base=std::min(base,l.voices[0].hz);
        }
        while(base<82.) base*=2.;
        while(base>=164.) base*=.5;
        int n=0;
        for(int i=0;i<nLayers;++i) {
            const auto& l=stack[order[i]];
            for(int j=0;j<l.count;++j) {
                double hz=l.voices[j].hz;
                while(hz<base*.9999999) hz*=2.;
                while(hz>=base*1.9999998) hz*=.5;
                bool known=false;
                for(int k=0;k<n;++k) if(std::abs(c.bank[k]/hz-1.)<1.e-6) {known=true; break;}
                if(!known) c.bank[n++]=hz;
            }
        }
        std::sort(c.bank,c.bank+n);
        for(int i=1;i<4;++i) for(int j=0;j<n;++j) c.bank[n*i+j]=(1<<i)*c.bank[j];
        c.count=4*n; c.left=0;
        for(int i=0;i<c.count;++i) c.bag[i]=i;
    }
    void pluck(Cloud& c) noexcept {
        if(!c.left) c.left=c.count;
        int k=int(random01()*c.left);
        if(c.left>1 && c.bank[c.bag[k]]==c.last) k=(k+1)%c.left;
        const double hz=c.last=c.bank[c.bag[k]];
        std::swap(c.bag[k],c.bag[--c.left]);
        auto& v=c.voices[c.step%16];
        v=Pluck{}; v.flip=c.pan>=3 && c.step%2;
        v.env=v.attack=1.; v.hz=hz; v.inc=hz/sr;
        v.decay=std::exp(-1./(sr*spread(.15,.245)));
        v.gain=spread(.075,.106)*(c.step++%4==0?1.13:1.)*std::min(1.,std::sqrt(770./hz));
    }
    void renderCloud(int slot,double& left,double& right) noexcept {
        auto& c=clouds[slot];
        if(!c.closed && c.count) {
            if(c.pulse<=0.) {pluck(c); c.pulse+=.5;}
            c.pulse-=c.tick;
        }
        c.ratio+=(c.ratioGoal-c.ratio)*smoothArp;
        c.copy+=(c.copyGoal-c.copy)*smoothArp;
        double dry=0.,mirror=0.;
        for(auto& v:c.voices) {
            if(v.env<.00008) continue;
            const double s=sine(v.p);
            const double z=sine(v.p>=.5?v.p*2.-1.:v.p*2.);
            const double colourTone=v.hz<sr*.14?.31*z+.14*(3*s-4*s*s*s):0.;
            const double y=(s+v.env*colourTone+c.copy*sine(v.q))*v.gain*v.env*(1.-v.attack);
            dry+=y; if(v.flip) mirror+=y;
            advance(v.p,v.inc); advance(v.q,v.inc*c.ratio);
            v.attack*=pluckAttack; v.env*=v.decay;
        }
        c.speed+=(c.targetSpeed-c.speed)*smoothArp;
        advance(c.phase,c.speed);
        const double a=.125+(461./4096.)*sine(c.phase);
        const double gl=sine(.25+a),gr=sine(a);
        left+=(dry-mirror)*gl+mirror*gr;
        right+=(dry-mirror)*gr+mirror*gl;

        // Schedule the next trip instead of moving a read head through
        // existing delay data. Tempo changes never pitch-bend in-flight taps.
        c.mix+=(c.targetMix-c.mix)*smoothArp;
        if(c.closed) c.halo+=(1.32-c.halo)*smoothArp*.19;
        auto& input=ring[slot][c.cursor];
        const double l=input.epoch==c.epoch?input.left:0.;
        const double r=input.epoch==c.epoch?input.right:0.;
        input.epoch=0;
        c.toneL+=(dry+.59*r-c.toneL)*darken;
        c.toneR+=(.59*l-c.toneR)*darken;
        if(std::abs(c.toneL)<1.e-12) c.toneL=0.;
        if(std::abs(c.toneR)<1.e-12) c.toneR=0.;
        int dest=c.cursor+c.lag; if(dest>=ringSize) dest-=ringSize;
        auto& out=ring[slot][dest];
        if(out.epoch!=c.epoch) out={0.,0.,c.epoch};
        out.left+=c.toneL; out.right+=c.toneR;
        left+=c.mix*c.halo*(l*.97+r*.19);
        right+=c.mix*c.halo*(r*.97+l*.19);
        if(++c.cursor==ringSize) c.cursor=0;
        if(c.closed && --c.tail<=0) c.epoch=0;
    }
    void clearRetiring() noexcept {
        for(auto& l:stack) if(l.active && l.retiring) l.release(.35,sr);
    }
    int findSlot() const noexcept {
        int candidate=0;
        double quietest=1.e9;
        for(int j=0;j<pool;++j) {
            const auto& l=stack[j];
            if(!l.active) return j;
            if(l.retiring && l.gate<quietest) {quietest=l.gate; candidate=j;}
        }
        return candidate;
    }
    void capture() noexcept {
        if(!armed||activeKeys()||!pending()) return;
        if(substitute) {
            clearRetiring();
            for(int j=0;j<nLayers;++j) stack[order[j]].release(5.2,sr);
            nLayers=0; substitute=false;
        } else if(nLayers==maxLayers) {
            clearRetiring(); stack[order[0]].release(5.2,sr);
            for(int j=1;j<nLayers;++j) order[j-1]=order[j];
            --nLayers;
        }
        const int slot=findSlot();
        auto& l=stack[slot];
        l=Layer{};
        for(auto& v:keys) {
            if(!v.selected || v.state!=waiting) continue;
            int k=l.count++;
            // Keep the oscillator phases and attack intact during handover.
            while(k>0 && l.voices[k-1].hz>v.hz) {l.voices[k]=l.voices[k-1]; --k;}
            l.voices[k]=v;
            v=Voice{};
        }
        if(!l.count) return;
        initialiseLayer(l);
        order[nLayers++]=slot;
        rebuild();
    }

public:
    void prepare(double sampleRate) {
        sr=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.,768000.):48000.;
        buildTables();
        ringSize=int(std::ceil(3.*sr))+2;
        for(auto& data:ring) data.resize(ringSize);
        handoff=1./(.28*sr); trimming=glide(.9); glowing=glide(.55);
        fadingReply=1./std::round(.16*sr); smoothing=glide(.018); shifting=glide(.58);
        smoothArp=glide(.035); darken=1.-std::exp(-tau*3200./sr); pluckAttack=std::exp(-1./(.012*sr));
        reset();
    }
    void reset() noexcept {
        for(auto& v:keys) v=Voice{};
        for(auto& l:stack) l.active=false;
        for(auto& c:clouds) c.epoch=0;
        nLayers=0; current=-1; serial=0;
        manualLow={}; phaseAM=0.;
        initial=true; armed=cfg.bloom; substitute=false;
        update(cfg,tempo);
        initial=true; // snap the first incoming host snapshot after prepare or reset
    }
    void seed(uint32_t value) noexcept {rng=value?value:1;}
    void update(const Params& p,double bpm) noexcept {
        // Call before processing note events at a parameter boundary.
        const bool changedWave=initial||cfg.wave!=p.wave;
        const bool changedBright=initial||cfg.bright!=p.bright;
        const bool changedTwin=initial||cfg.detune!=p.detune;
        const bool wasHeld=cfg.hold;
        const bool wasArmed=cfg.bloom;
        const bool wasReplace=cfg.replace;
        cfg=p;
        // Constrain oscillator and clock inputs, even on a malformed host snapshot.
        cfg.bright=bounded(p.bright,120.f,16000.f,4200.f);
        cfg.tuning=bounded(p.tuning,100.f,1000.f,432.f);
        cfg.detune=bounded(p.detune,0.f,15.f,0.f);
        cfg.attack=bounded(p.attack,.005f,2.f,.24f);
        cfg.release=bounded(p.release,.04f,5.f,1.35f);
        cfg.rate=bounded(p.rate,0.f,60.f,0.f);
        cfg.depth=bounded(p.depth,0.f,90.f,0.f);
        cfg.space=bounded(p.space,0.f,100.f,21.f);
        cfg.pace=bounded(p.pace,.55f,1.85f,1.f);
        cfg.wave=std::clamp(cfg.wave,0,4);
        tempo=std::isfinite(bpm)&&bpm>0.?std::clamp(bpm,30.,240.):72.;
        beats=tempo/(60.*sr);
        if(changedBright) colourGoal=brightness();
        if(changedTwin) targetRatio=std::exp2(cfg.detune/1200.);
        targetAM=cfg.rate>0?.01*cfg.depth:0.;
        if(initial) {
            tuningRatio=targetRatio; twin=cfg.detune>0?.42:0.;
            colour=colourGoal; pace=cfg.pace; am=targetAM; speedAM=cfg.rate;
        }
        if(changedWave) for(auto& v:keys) {
            if(v.state==idle||v.state==fading) continue;
            v.wave=cfg.wave; v.index=table(v.wave,v.hz*1.009);
        }
        if(!cfg.bloom && armed) stop();
        if(cfg.bloom && (!wasArmed || initial)) {armed=true; collect();}
        if(wasReplace!=cfg.replace) replaceNext(cfg.replace);
        if(wasHeld && !cfg.hold) {
            for(auto& v:keys) if(v.state==sustained) letGo(v);
            capture();
        }
        if(current>=0) syncCloud(clouds[current]);
        initial=false;
    }
    void noteOn(int midi,float velocity) noexcept {
        if(midi<0||midi>=firstPad+9||!std::isfinite(velocity)) return;
        if(velocity<=0.f) {noteOff(midi); return;}
        Voice* old=nullptr;
        for(auto& v:keys) if(v.state==down||v.state==sustained) {
            if(v.midi==midi) {old=&v; break;}
            if(!old||v.serial<old->serial) old=&v;
        }
        if(old && (old->midi==midi||activeKeys()>=maxKeys)) {
            if(old->selected) drop();
            old->release(.027,sr);
        }
        Voice* slot=nullptr;
        for(auto& v:keys) {
            if(v.state==idle) {slot=&v; break;}
            if(v.state==fading && (!slot||v.amplitude<slot->amplitude)) slot=&v;
        }
        if(!slot) return;
        auto& v=*slot;
        v=Voice{}; v.state=down; v.midi=midi; v.serial=++serial;
        v.hz=midi>=firstPad?double(tones[midi-firstPad]):cfg.tuning*std::exp2((midi-69)/12.);
        v.wave=cfg.wave; v.index=table(v.wave,v.hz*1.009);
        v.inc=v.index?v.hz/sr:0.;
        v.level=.19*(.15+.85*std::min(1.f,velocity));
        v.amplitude=.000001; v.attackStep=(v.level-v.amplitude)/std::max(1.,cfg.attack*sr);
        collect();
    }
    void noteOff(int midi) noexcept {
        for(auto& v:keys) if(v.midi==midi && v.state==down) {
            if(cfg.hold) v.state=sustained;
            else {letGo(v); capture();}
            return;
        }
    }
    void clearManual() noexcept {
        drop();
        for(auto& v:keys) if(v.state!=idle) v.release(.027,sr);
    }
    void stop() noexcept {
        armed=false; substitute=false; drop();
        for(auto& l:stack) if(l.active) l.release(1.35+cfg.release,sr);
        nLayers=0;
        if(current>=0) {
            auto& c=clouds[current]; c.closed=true;
            c.tail=int(5.6*sr+19.*c.lag); current=-1;
        }
    }
    void undo() noexcept {
        if(substitute || nLayers<2 || pending()) return;
        clearRetiring(); stack[order[--nLayers]].release(5.2,sr);
        rebuild();
    }
    void replaceNext(bool enabled) noexcept {substitute=enabled && nLayers>0;}
    bool replacing() const noexcept {return substitute;}
    int layers() const noexcept {return nLayers;}
    int reply() const noexcept {return nLayers?stack[order[nLayers-1]].last:0;}
    float replyHz() const noexcept {
        if(!nLayers) return 0.f;
        const auto& l=stack[order[nLayers-1]];
        return l.count==1?float(l.voices[0].hz*l.last/528.):0.f;
    }
    bool sounding() const noexcept {return activeKeys()>0;}
    int lastKey() const noexcept {
        int id=-1; uint64_t time=0;
        for(const auto& v:keys) if((v.state==down||v.state==sustained)&&v.serial>time) {
            id=v.midi; time=v.serial;
        }
        return id;
    }
    bool held(int key) const noexcept {
        for(const auto& v:keys) if((v.state==down||v.state==sustained)&&v.midi==key) return true;
        return false;
    }
    uint32_t heldMask(int base) const noexcept {
        uint32_t mask=0;
        for(const auto& v:keys) if(v.state==down||v.state==sustained) {
            const uint32_t offset=uint32_t(v.midi)-uint32_t(base);
            if(offset<32) mask|=1u<<offset;
        }
        return mask;
    }
    Signals tick() noexcept {
        colour.move(colourGoal,smoothing);
        twin+=((cfg.detune>0.f?.42:0.)-twin)*smoothing;
        tuningRatio+=(targetRatio-tuningRatio)*smoothing;
        speedAM+=(cfg.rate-speedAM)*smoothing;
        am+=(targetAM-am)*smoothing;
        pace+=(cfg.pace-pace)*shifting;
        const double mod=(1.+am*sine(phaseAM))/(1.+am);
        advance(phaseAM,speedAM/sr);
        double manual=0.,pad=0.,left=0.,right=0.;
        for(auto& v:keys) if(v.state!=idle) manual+=v.tick(*this);
        for(auto& l:stack) if(l.active) pad+=renderLayer(l,manual);
        for(int i=0;i<3;++i) if(clouds[i].epoch) renderCloud(i,left,right);
        return {float(mod*manualLow.tick(manual,colour)),float(mod*pad),float(mod*left),float(mod*right)};
    }
};
} // namespace nv
