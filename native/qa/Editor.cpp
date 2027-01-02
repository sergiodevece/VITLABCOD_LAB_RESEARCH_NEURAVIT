#include "Processor.h"
#include "Editor.h"
#include <iostream>
using namespace juce;
int main() {
    ScopedJuceInitialiser_GUI gui;
    NeuravitProcessor proc;
    proc.prepareToPlay (48000, 256);
    AudioBuffer<float> out (2,256);
    MidiBuffer midi;
    const auto step=[&](){proc.processBlock(out,midi);};
    for (int i=0;i<14;++i) {
        proc.panic(); step();
        proc.selectPreset(i);
        step();
        auto editor=std::unique_ptr<AudioProcessorEditor>(proc.createEditor());
        editor->setSize(1080,780); editor->setVisible(true);
        auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
        if (!image.isValid()) return 8;
        auto *panel=editor->getComponentAt(95,150)->getParentComponent();
        auto *key=editor->getComponentAt(95,719);
        if(!panel||!key) return 7;
        auto toggle=[&](int x,int y,bool on) {
            auto* b=dynamic_cast<Button*>(editor->getComponentAt(x,y));
            if(!b) exit(9);
            b->setToggleState(on,sendNotificationSync);
            step();
        };
        auto hit=[&](float x,float y,int keyID) {
            auto pos=Point<float>(x,y);
            MouseEvent event(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(ModifierKeys::leftButtonModifier),0,0,0,0,0,key,key,Time::getCurrentTime(),pos,Time::getCurrentTime(),1,false);
            key->mouseDown(event);step();
            if(proc.lastKey()!=keyID) {
                std::cerr << "PRESS " << keyID <<" found "<<proc.lastKey()<<std::endl;
                exit(10);
            }
            key->mouseUp(event);step();
            if(proc.held(keyID)) exit(11);
        };
        int n0=nv::presets[i].note/12*12;
        int n=0;
        for(int x=0;x<15;++x) {
            hit((x+.5f)*68.f,140,n0+n++);
            if (x==14) break;
            if (x%7!=2 && x%7!=6) hit((x+1.f)*68.f,52,n0+n++);
        }
        if(i==4)for(int j=0;j<9;++j) hit((j+.5f)*1020/9,12,128+j);
        toggle(572,478,true);
        hit(34,140,n0);
        if (proc.layers()!=1) return 12;
        toggle(572,478,false);
        if (proc.layers()!=0) return 13;
        auto* dial=dynamic_cast<Slider*>(editor->getComponentAt(93,341));
        if(!dial)return 14;
        dial->setValue(2750,sendNotificationSync); step();
        if(proc.state.getRawParameterValue("bright")->load()!=2750) return 15;
        std::cout << "Patch " << i+1 << ": render, keyboard, BLOOM, slider OK\n";
    }
}
