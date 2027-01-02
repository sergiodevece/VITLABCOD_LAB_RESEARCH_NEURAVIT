#pragma once
#include "Model.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace nv {

// Stereo ambience for POLAR. All storage is allocated by prepare(). Clearing a
// delay invalidates its history without zeroing seconds of audio in the callback.
class Space {
    static constexpr double pi = 3.14159265358979323846;
    static float pole(double samples) { return float(-std::expm1(-1.0 / samples)); }
    static float smooth(float x) {
        x = std::clamp(x, 0.f, 1.f);
        return x*x*(3.f-2.f*x);
    }
    static int frames(double s) { return std::max(1, int(std::lround(s))); }
    static float flush(float x) { return std::abs(x)<1.e-25f ? 0.f : x; }
    struct Stereo {
        float l=0, r=0;
        Stereo operator+(Stereo b) const { return {l+b.l,r+b.r}; }
        Stereo operator*(float v) const { return {l*v,r*v}; }
        float mid() const { return (l+r)*.5f; }
    };
    template<class T=float> struct Ring {
        std::vector<T> buf;
        int pos=0, valid=0, capacity=0;
        void init(int length) {
            buf.resize(std::size_t(length));
            capacity=length;
            reset();
        }
        void reset() { pos=0; valid=0; }
        T read(int age) const {
            if(age>valid) return {};
            int i=pos-age;
            return buf[std::size_t(i<0 ? i+capacity : i)];
        }
        void push(T x) {
            buf[std::size_t(pos)]=x;
            if(++pos==capacity) pos=0;
            if(valid<capacity) ++valid;
        }
        T shift(T x) {
            T y=read(capacity);
            push(x);
            return y;
        }
    };
    struct Slew {
        float value=0, goal=0, speed=0;
        void set(float x,float k,bool snap) {
            goal=x;
            speed=k;
            if(snap) value=x;
        }
        float tick() {
            value+=speed*(goal-value);
            if(std::abs(value)<1.e-12f) value=0;
            return value;
        }
    };
    struct Filter {
        double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
        void init(double sr,double hz,double q,bool hp=false) {
            double w=2*pi*std::min(hz,.45*sr)/sr, c=std::cos(w);
            double alpha=std::sin(w)/(2*q), inv=1/(1+alpha);
            b0=b2=(1+(hp?c:-c))*.5*inv;
            b1=(hp?-2:2)*b0;
            a1=-2*c*inv;
            a2=(1-alpha)*inv;
        }
        void reset() { z1=z2=0; }
        float run(float x) {
            double y=x*b0+z1;
            z1=x*b1+z2-a1*y;
            z2=x*b2-a2*y;
            if(std::abs(z1)+std::abs(z2)<1.e-25) reset();
            return float(y);
        }
    };
    struct Osc {
        double x=1,y=0,c=1,s=0;
        void init(double hz,double sr) {
            c=std::cos(2*pi*hz/sr);
            s=std::sin(2*pi*hz/sr);
            reset();
        }
        void reset() { x=1; y=0; }
        float next() {
            const double a=x*c-y*s;
            y=x*s+y*c;
            x=a;
            return float(y);
        }
    };
    struct AllPass {
        Ring<> d;
        float g=0;
        void init(double samples,float gain) { d.init(frames(samples)); g=gain; }
        float tick(float x) {
            const float y=d.read(d.capacity)-g*x;
            d.push(flush(x+g*y));
            return y;
        }
    };
    // Two input diffusers, eight scattering paths and two output diffusers
    // per side. Decay is specified in seconds to -60 dB from the pre-delay.
    // Hadamard mixing preserves energy. Loss and injection weights depend
    // on each individual flight time, independent of host sample rate.
    struct Field {
        struct Path {
            Ring<> d;
            float gain=0, input=0, dark=0, low=0;
        };
        std::array<Path,8> paths;
        AllPass diff[2][4];
        Ring<Stereo> pre;
        float tone=0, damp=0, direct=0, trim=0;
        float low[2]={};
        Osc motion;
        float drift=0;
        int idle=0, limit=1;
        void prepare(double sr,double duration,double delay,bool room) {
            constexpr double spread[]={.2417,.3404,.4949,.7341,.8759,1.0231,1.2087,1.4461};
            const double span=room?.039:(duration<6?.059:.086);
            pre.init(frames(sr*delay)-frames(sr*span*spread[0]));
            for(int i=0;i<8;i++) {
                auto& p=paths[std::size_t(i)];
                int n=frames(sr*span*spread[i]);
                p.d.init(n);
                p.gain=float(std::exp(-6.908*n/(sr*(duration-delay))));
                p.input=std::sqrt(1.f-p.gain*p.gain);
                p.dark=(1.f-p.gain)*(room?.09f:.48f);
            }
            constexpr double times[2][4]={{.00191,.00437,.00683,.00919},
                                          {.00239,.00373,.00589,.01087}};
            constexpr float gains[]={.61f,-.58f,.57f,.62f};
            for(int c=0;c<2;++c) for(int j=0;j<4;++j)
                diff[c][j].init(sr*times[c][j]*span/.059*(room?1.:(j<2?1.45:2.75)),gains[j]);
            motion.init(room?.131:(duration<6?.094:.079),sr);
            drift=float(sr*.00024);
            tone=room?.46f:float(1-std::exp(-2*pi*4100/sr));
            damp=float(1-std::exp(-2*pi*5300/sr));
            direct=room?.074f:(duration>6?.50f:.46f);
            // Calibrated against the web impulse responses at 44.1/48/96 kHz.
            trim=room ? float(.00145*44100./sr*std::sqrt(sr*duration*.77/.30))
                      : float(.63*std::pow(std::clamp(sr/48000.,.5,2.),.29));
            limit=frames(sr*duration*1.6);
            reset();
        }
        void reset() {
            pre.reset();
            for(auto& row:diff) for(auto& ap:row) ap.d.reset();
            for(auto& p:paths) { p.d.reset(); p.low=0; }
            low[0]=low[1]=0;
            motion.reset();
            idle=limit;
        }
        float in(int c,float x) {
            low[c]=flush(low[c]+tone*(x-low[c]));
            return diff[c][1].tick(diff[c][0].tick(low[c]+direct*(x-low[c])));
        }
        float out(int c,float x) {
            return trim*diff[c][3].tick(diff[c][2].tick(.5f*x));
        }
        static void mix(float& a,float& b) {
            const float v=a;
            a=v+b; b=v-b;
        }
        Stereo tick(Stereo x) {
            if(x.l==0 && x.r==0) {
                if(idle==limit) return {};
                if(++idle==limit) { reset(); return {}; }
            } else idle=0;
            const auto v=pre.shift(x);
            const float l=in(0,v.l), r=in(1,v.r);
            float a[8];
            const float phase=motion.next();
            for(int i=0;i<8;++i) {
                auto& p=paths[std::size_t(i)];
                if(i==1 || i==6) {
                    const float u=drift*(1.0f+(i==1?phase:-phase));
                    const int j=int(u);
                    const float older=p.d.read(p.d.capacity-j);
                    a[i]=older+(u-float(j))*(p.d.read(p.d.capacity-j-1)-older);
                } else a[i]=p.d.read(p.d.capacity);
            }
            const Stereo y{out(0,a[0]+a[1]-a[4]+a[5]),out(1,a[2]-a[3]+a[6]+a[7])};
            for(int i=0;i<8;i+=2) mix(a[i],a[i+1]);
            for(int i=0;i<8;i+=4) { mix(a[i],a[i+2]); mix(a[i+1],a[i+3]); }
            for(int i=0;i<4;i++) mix(a[i],a[i+4]);
            constexpr int perm[]={3,6,0,4,7,2,5,1};
            for(int i=0;i<8;i++) {
                auto& p=paths[std::size_t(i)];
                const float f=a[perm[i]]*.35355339f;
                p.low=flush(p.low+damp*(f-p.low));
                p.d.push(flush(p.input*((i&2)?r:l)+p.gain*(f+p.dark*(p.low-f))));
            }
            return y;
        }
    };
    // Slow modulation on diffuse keyboard returns only, never on a dry note.
    struct Drift {
        Ring<> d;
        Osc sine;
        float base=0, amount=0;
        void prepare(double sr,int i) {
            constexpr double rates[]={.091,.119,.149,.173};
            base=float(sr*(.004+.001*(i%2)));
            amount=float(sr*(i>=2?.00085:.00052));
            d.init(int(base+amount)+2);
            sine.init(rates[i],sr);
        }
        float run(float x) {
            float t=base+sine.next()*amount;
            int k=int(t);
            float v=d.read(k);
            float y=v+(t-float(k))*(d.read(k+1)-v);
            d.push(x);
            return y;
        }
    };
    struct TapPair {
        Ring<> d;
        Filter low;
        Slew amount;
        int left=0;
    };
    Field manualRoom, manualHall, manualPolar, bloomRoom, bloomHall, arpPolar;
    TapPair pairs[5];
    Drift drift[4];
    Ring<> reflections;
    int ages[4]={};
    Stereo pans[4];
    Filter hpRoom,hpEcho,hpPad,lpPad,hpArp[2],lpArp[2],cut[2][2];
    Slew send,dry,echo,early,medium,late,hallSend,polarSend,width,wet,air,level,volume;
    double rate=48000;
    float fast=0, normal=0, slow=0, mvol=0, mlevel=0, mair=0, mcut=0;
    float cutoff=0, target=0;
    int control=0;
    bool initial=true, sounding=false;
    int swellIndex=0, quarter=0;
    float bloom=0, swell=1, swellNormal=0, rise=0, fall=0;
    float compressor=1, attack=0, release=0;

    float tail() {
        if(swellIndex>=0 && swellIndex<9*quarter) {
            // Eight 250 ms targets followed by a short hold.
            constexpr float curve[]={.0380602f,.146447f,.308658f,.5f,.691342f,.853553f,.96194f,1.f};
            int k=std::min(7,swellIndex++/quarter);
            swell+=rise*(1+bloom*(1.94f*curve[k]-.64f)-swell);
        } else if(swellIndex<0) {
            swell+=swellNormal*((sounding?1-.64f*bloom:1)-swell);
        } else swell+=fall*(1-swell);
        return swell;
    }
    Stereo keyboard(float mono) {
        float x=mono*send.tick();
        float b=hpEcho.run(x);
        Stereo y{};
        for(auto& p:pairs) {
            float band=p.low.run(b);
            float a=p.amount.tick();
            y.l+=p.d.read(p.left)*a;
            b=p.d.shift(band);
            y.r+=b*.91f*a;
        }
        y=y*echo.tick();
        float input=hpRoom.run(x)+.4f*y.mid();
        const Stereo src{input,input};
        const auto room=manualRoom.tick(src);
        const auto hall=manualHall.tick(src*hallSend.tick());
        const auto polar=manualPolar.tick(src*polarSend.tick());
        Stereo med{drift[0].run(hall.l),drift[1].run(hall.r)};
        Stereo field{drift[2].run(polar.l),drift[3].run(polar.r)};
        y=y+room*early.tick()+med*medium.tick()+field*(late.tick()*tail());
        const float w=width.tick();
        const float m=y.mid()*(1-w), d=mono*dry.tick(), g=wet.tick();
        return {d+g*(m+w*y.l),d+g*(m+w*y.r)};
    }
    void setCut() {
        float hz=std::exp2(cutoff);
        for(auto& side:cut) {
            side[0].init(rate,hz,.5411961);
            side[1].init(rate,hz,1.30656296);
        }
    }
    Stereo garden(float pad,float left,float right) {
        const float band=lpPad.run(hpPad.run(pad));
        Stereo taps{};
        for(int i=0;i<4;++i) taps=taps+pans[i]*reflections.read(ages[i]);
        reflections.push(band);
        const Stereo arp{left,right};
        const Stereo spray=Stereo{band,band}+taps+arp*.74f;
        const Stereo room=bloomRoom.tick(spray);
        const Stereo hall=bloomHall.tick(spray);
        const Stereo pluck{lpArp[0].run(hpArp[0].run(left)),lpArp[1].run(hpArp[1].run(right))};
        const float mid=.4f*pluck.mid();
        const Stereo polar=arpPolar.tick(pluck*.60f+Stereo{mid,mid});
        const float center=pad/.68f;
        const Stereo sum=Stereo{center,center}+taps+arp+room*.77f+hall*.75f+polar*air.tick();
        if(++control==16) {
            control=0;
            if(target!=cutoff) {
                cutoff+=mcut*(target-cutoff);
                if(std::abs(target-cutoff)<.0001f) cutoff=target;
                setCut();
            }
        }
        const float k=level.tick();
        return {k*cut[0][1].run(cut[0][0].run(sum.l)), k*cut[1][1].run(cut[1][0].run(sum.r))};
    }
    // Stereo linked peak compressor with a 4 dB knee and no look-ahead.
    // An instantaneous safety ceiling catches peaks during the 2 ms attack.
    float limit(float peak) {
        float goal=1;
        if(peak>.35481339f) {
            float d=20*std::log10(peak)+7;
            float reduction=d<2.f?(d+2)*(d+2)*.125f:d;
            goal=std::exp(-.10745397f*reduction); // 15:1
        }
        compressor+=(goal<compressor?attack:release)*(goal-compressor);
        return peak*compressor>.98f?.98f/peak:compressor;
    }
public:
    void prepare(double sampleRate) {
        rate=std::max(8000.0,sampleRate);
        for(auto* f:{&manualRoom,&bloomRoom}) f->prepare(rate,2.7,.022,true);
        for(auto* f:{&manualHall,&bloomHall}) f->prepare(rate,5.8,.047,false);
        for(auto* f:{&manualPolar,&arpPolar}) f->prepare(rate,13.2,.083,false);
        constexpr double seconds[]={.337,.503,.840,1.343,1.680,2.183,2.520,3.023,3.360,3.863};
        int prev=0;
        for(int i=0;i<5;++i) {
            int end=frames(rate*seconds[2*i+1]);
            pairs[i].left=frames(rate*seconds[2*i])-prev;
            pairs[i].d.init(end-prev);
            pairs[i].low.init(rate,4900-i*540,.6958);
            prev=end;
        }
        constexpr double delays[]={.391,.641,1.032,1.673};
        constexpr double pan[]={-.68,.72,-.39,.52};
        constexpr float gain[]={.22f,.19f,.115f,.082f};
        for(int i=0;i<4;++i) {
            ages[i]=frames(rate*delays[i]);
            double a=pi*.25*(1+pan[i]);
            pans[i]={gain[i]*float(std::cos(a)),gain[i]*float(std::sin(a))};
            drift[i].prepare(rate,i);
        }
        reflections.init(ages[3]);
        hpRoom.init(rate,135,.6958,true);
        hpEcho.init(rate,220,.6958,true);
        hpPad.init(rate,47,.69984,true);
        lpPad.init(rate,5400,.69984);
        for(int c=0;c<2;c++) {
            hpArp[c].init(rate,152,.7071,true);
            lpArp[c].init(rate,std::min(6200.,.42*rate),.7071);
        }
        fast=pole(.024*rate); normal=pole(.047*rate); slow=pole(.078*rate);
        mvol=pole(.018*rate); mlevel=pole(.032*rate); mair=pole(.067*rate);
        mcut=pole(.026*rate/16);
        quarter=frames(.25*rate);
        rise=pole(.19*rate); fall=pole(1.10*rate); swellNormal=pole(.082*rate);
        attack=pole(.002*rate); release=pole(.15*rate);
        reset();
        update(Params{});
        initial=true;
    }
    void reset() {
        for(auto* f:{&manualRoom,&manualHall,&manualPolar,&bloomRoom,&bloomHall,&arpPolar}) f->reset();
        for(auto& p:pairs) { p.d.reset(); p.low.reset(); }
        for(auto& d:drift) { d.d.reset(); d.sine.reset(); }
        reflections.reset();
        hpRoom.reset(); hpEcho.reset(); hpPad.reset(); lpPad.reset();
        for(int c=0;c<2;++c) {
            hpArp[c].reset(); lpArp[c].reset();
            for(auto& f:cut[c]) f.reset();
        }
        sounding=false; swellIndex=-1; swell=1;
        compressor=1; control=0;
        initial=true;
    }
    void gate(bool active, bool swellOnRelease=true) {
        if(sounding==active) return;
        sounding=active;
        swellIndex=!active && swellOnRelease && bloom>0 ? 0 : -1;
    }
    void update(const Params& p) {
        const float x=std::clamp(p.space*.01f,0.f,1.f);
        const float a=smooth((x-.23f)/.43f)*float(pi*.5);
        const float b=smooth((x-.55f)/.45f)*float(pi*.5);
        const float g=.98f*(1-(1-x)*(1-x)*(1-x))+.48f*x*x;
        const float mid=g*std::sin(a)*std::cos(b);
        const float far=g*std::sin(a)*std::sin(b);
        const float e=smooth((x-.34f)/.66f);
        const float w=.14f+.86f*smooth(x);
        float feedback=1;
        for(auto& t:pairs) {
            t.amount.set(feedback,normal,initial);
            feedback*=.65f*e;
        }
        bloom=smooth((x-.85f)/.15f);
        send.set(smooth(x/.06f),normal,initial);
        dry.set(1-.32f*x*x,normal,initial);
        echo.set(.365f*e,normal,initial);
        early.set(g*std::cos(a),normal,initial);
        medium.set(mid,slow,initial);
        late.set(far,slow,initial);
        hallSend.set(std::clamp(mid*32.f,0.f,1.f),normal,initial);
        polarSend.set(std::clamp(far*32.f,0.f,1.f),normal,initial);
        width.set(w,normal,initial);
        wet.set(smooth(x/.10f)*std::sqrt(2/(1+w*w)),fast,initial);
        air.set(1.65f+1.65f*x,mair,initial);
        level.set(p.level*.01f,mlevel,initial);
        volume.set(p.volume*.0062f,mvol,initial);
        target=std::log2(std::clamp(p.cutoff,60.f,16000.f));
        if(initial) { cutoff=target; setCut(); }
        initial=false;
    }
    void tick(float manual,float pad,float left,float right,float& outLeft,float& outRight) {
        const Stereo y=(keyboard(manual)+garden(pad,left,right))*volume.tick();
        const float k=limit(std::max(std::abs(y.l),std::abs(y.r)));
        outLeft=y.l*k;
        outRight=y.r*k;
    }
};

} // namespace nv
