#include "Processor.h"
#include "Editor.h"
#include "Engine.h"
#include "Space.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr const char* ids[]{"bright","detune","attack","release","rate","depth","space","volume",
                            "tuning","cutoff","level","wave","pan","pace","bloom","hold"};
constexpr float speeds[]{.55f,1.f,1.85f};
void put(juce::AudioProcessorValueTreeState& s, int index, float value, bool gestures) {
    auto* a=s.getParameter(ids[index]);
    if(gestures) a->beginChangeGesture();
    a->setValueNotifyingHost(a->convertTo0to1(value));
    if(gestures) a->endChangeGesture();
}
}

struct NeuravitProcessor::Rack {
    nv::Engine engine;
    nv::Space space;
    bool pedal=false;
    void reset() {
        engine.reset();
        space.reset();
        pedal=false;
    }
};

NeuravitProcessor::Layout NeuravitProcessor::makeLayout() {
    using namespace juce;
    Layout layout;
    auto dial=[&](int i, const char* name, float a, float b, float step, float value, const char* unit, float centre=0) {
        NormalisableRange<float> range(a,b,step);
        if(centre>0) range.setSkewForCentre(centre);
        layout.add(std::make_unique<AudioParameterFloat>(ParameterID(ids[i],1), String::fromUTF8(name), range, value,
                                  AudioParameterFloatAttributes{}.withLabel(unit)));
    };
    dial(0,"Brillo",120,16000,1,4200,"Hz",std::sqrt(120.f*16000));
    dial(1,"Doble",0,15,.1f,0,"ct");
    dial(2,"Ataque",.005f,2,.001f,.24f,"s",.1f);
    dial(3,"Release",.04f,5,.01f,1.35f,"s",std::sqrt(.2f));
    dial(4,"Velocidad AM",0,60,.01f,0,"Hz");
    dial(5,"Profundidad",0,90,1,0,"%");
    dial(6,"Espacio",0,100,1,21,"%");
    dial(7,"Volumen",0,100,1,30,"%");
    dial(8,"Afinación La4",320,480,0,432,"Hz");
    dial(9,"Filtro BLOOM",60,16000,1,16000,"Hz",std::sqrt(60.f*16000));
    dial(10,"Nivel BLOOM",0,100,1,68,"%");
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID(ids[11],1),"Onda",
        StringArray{"Seno",String::fromUTF8("Ámbar"),"Cristal","Cuerda",String::fromUTF8("Órgano")},1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID(ids[12],1),"Pan ARP",
        StringArray{"1/1","1/2","1/4","1/8","1/16","1/32"},1));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID(ids[13],1),"Movimiento",
        StringArray{"Lento","Natural","Vivo"},1));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID(ids[14],1),"BLOOM",false));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID(ids[15],1),"Hold",false));
    return layout;
}

NeuravitProcessor::NeuravitProcessor()
    : AudioProcessor(BusesProperties().withOutput("Stereo",juce::AudioChannelSet::stereo(),true)),
      state(*this,nullptr,"NEURAVIT_01",makeLayout()),rack(std::make_unique<Rack>()) {
    for(size_t i=0;i<controls.size();++i) controls[i]=state.getRawParameterValue(ids[i]);
    rack->engine.seed(juce::uint32(juce::Random::getSystemRandom().nextInt()));
    for(auto& k:keys) k.store(0);
}
NeuravitProcessor::~NeuravitProcessor() = default;
juce::AudioProcessorEditor* NeuravitProcessor::createEditor() { return new NeuravitEditor(*this); }
bool NeuravitProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainInputChannelSet().isDisabled() && l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();
}
nv::Params NeuravitProcessor::snapshot() const {
    nv::Params p;
    auto read=[&](int i) { return controls[size_t(i)]->load(std::memory_order_relaxed); };
    p.bright=read(0); p.detune=read(1); p.attack=read(2); p.release=read(3);
    p.rate=read(4); p.depth=read(5); p.space=read(6); p.volume=read(7);
    p.tuning=read(8); p.cutoff=read(9); p.level=read(10);
    p.wave=int(read(11)); p.pan=int(read(12)); p.pace=speeds[std::clamp(int(read(13)),0,2)];
    p.bloom=read(14)>.5f; p.hold=read(15)>.5f;
    return p;
}
void NeuravitProcessor::prepareToPlay(double sr,int) {
    rack->engine.prepare(sr);
    rack->space.prepare(sr);
    rack->pedal=false;
    publish();
}
void NeuravitProcessor::reset() { kill.store(true); }
void NeuravitProcessor::releaseResources() { reset(); }
void NeuravitProcessor::panic() {
    put(state,14,0,true);
    put(state,15,0,true);
    reset();
}
void NeuravitProcessor::enqueue(int cmd) {
    int a,b,c,d;
    fifo.prepareToWrite(1,a,b,c,d);
    if(b==0) { kill.store(true); return; }
    events[a]=cmd;
    fifo.finishedWrite(1);
}
void NeuravitProcessor::publish() {
    auto& e=rack->engine;
    for(size_t i=0;i<keys.size();++i) keys[i].store(e.heldMask(int(i)*32));
    count.store(e.layers()); replaceFlag.store(e.replacing()); answer.store(e.reply());
    frequency.store(e.replyHz()); last.store(e.lastKey());
}
void NeuravitProcessor::processBlock(juce::AudioBuffer<float>& out,juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    out.clear();
    if(out.getNumChannels()<2) { midi.clear(); return; }
    auto& e=rack->engine;
    auto& fx=rack->space;
    double bpm=72;
    if(auto* ph=getPlayHead()) if(auto pos=ph->getPosition()) if(auto b=pos->getBpm())
        if(std::isfinite(*b) && *b>0) bpm=std::clamp(*b,30.,240.);
    clockBpm.store(bpm);
    const auto p=snapshot();
    auto refresh=[&] {
        auto q=p;
        q.hold=q.hold||rack->pedal;
        e.update(q,bpm);
        fx.update(q);
    };
    const bool flush=kill.exchange(false);
    if(flush) rack->reset();
    if(clearKeys.exchange(false)) e.clearManual();
    refresh();
    {
        auto batch=fifo.read(fifo.getNumReady());
        if(!flush) batch.forEach([&](int i) {
            const int cmd=events[i];
            if(cmd==200) e.undo();
            else if(cmd==201) e.replaceNext(!e.replacing());
            else if(cmd>0) e.noteOn(cmd-1,.86f);
            else e.noteOff(-cmd-1);
        });
    }
    auto* l=out.getWritePointer(0);
    auto* r=out.getWritePointer(1);
    int index=0;
    auto render=[&](int end) {
        fx.gate(e.sounding(), !p.bloom);
        for(;index<end;++index) {
            const auto v=e.tick();
            fx.tick(v.manual,v.pad,v.left,v.right,l[index],r[index]);
        }
    };
    for(const auto meta:midi) {
        if(meta.numBytes<3) continue; // Never construct a heap-backed SysEx message here.
        render(std::clamp(meta.samplePosition,index,out.getNumSamples()));
        const int command=meta.data[0]&0xf0;
        const int key=meta.data[1]&127, value=meta.data[2]&127;
        if(command==0x90 && value>0) e.noteOn(key,float(value)/127);
        else if(command==0x80 || command==0x90) e.noteOff(key);
        else if(command==0xb0) {
            if(key==64 || key==121) { rack->pedal=(key==64 && value>=64); refresh(); }
            if(key==123) { for(int k=0;k<128;++k) e.noteOff(k); }
            if(key==120) { rack->reset(); refresh(); }
        }
    }
    render(out.getNumSamples());
    midi.clear();
    publish();
}
void NeuravitProcessor::load(int i,bool gestures) {
    if(i<0||i>=getNumPrograms()) return;
    const auto& p=nv::presets[i];
    const float values[]{p.bright,p.detune,p.attack,p.release,p.rate,p.depth,p.space};
    for(int j=0;j<7;++j) put(state,j,values[j],gestures);
    put(state,8,p.tuning,gestures);
    put(state,11,float(p.wave),gestures);
    program.store(i);
    clearKeys.store(true);
}
void NeuravitProcessor::selectPreset(int i) { load(i,true); }
void NeuravitProcessor::setCurrentProgram(int i) { load(i,false); }
const juce::String NeuravitProcessor::getProgramName(int i) {
    if(i<0||i>=getNumPrograms()) return {};
    return juce::String(i+1).paddedLeft('0',2)+"  "+juce::String::fromUTF8(nv::presets[i].name);
}
void NeuravitProcessor::getStateInformation(juce::MemoryBlock& block) {
    auto copy=state.copyState();
    copy.setProperty("program",presetIndex(),nullptr);
    if(auto xml=copy.createXml()) copyXmlToBinary(*xml,block);
}
void NeuravitProcessor::setStateInformation(const void* data,int bytes) {
    auto xml=getXmlFromBinary(data,bytes);
    if(!xml||!xml->hasTagName("NEURAVIT_01")) return;
    auto tree=juce::ValueTree::fromXml(*xml);
    if(!tree.isValid()) return;
    for(auto node:tree)
        if(!std::isfinite(double(node.getProperty("value",0)))) return;
    state.replaceState(tree);
    program.store(std::clamp(int(tree.getProperty("program",0)),0,13));
    reset();
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NeuravitProcessor; }
