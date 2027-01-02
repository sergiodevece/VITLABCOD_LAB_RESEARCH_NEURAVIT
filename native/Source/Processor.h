#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presets.h"
#include <atomic>
#include <array>
#include <memory>

class NeuravitProcessor final : public juce::AudioProcessor {
public:
    NeuravitProcessor();
    ~NeuravitProcessor() override;
    const juce::String getName() const override { return "NEURAVIT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool hasEditor() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    double getTailLengthSeconds() const override { return 80.0; }
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    void reset() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    int getNumPrograms() override { return 14; }
    int getCurrentProgram() override { return presetIndex(); }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState state;
    void selectPreset(int);
    int presetIndex() const { return program.load(); }
    void keyOn(int key) { enqueue(key+1); }
    void keyOff(int key) { enqueue(-1-key); }
    void panic();
    void undo() { enqueue(200); }
    void replaceNext() { enqueue(201); }
    bool replacing() const { return replaceFlag.load(); }
    int layers() const { return count.load(); }
    int reply() const { return answer.load(); }
    float replyHz() const { return frequency.load(); }
    int lastKey() const { return last.load(); }
    double tempo() const { return clockBpm.load(); }
    bool held(int key) const {
        return key>=0 && key<137 && (keys[size_t(key)/32].load() & (1u<<(key%32)))!=0;
    }
private:
    struct Rack;
    std::unique_ptr<Rack> rack;
    using Layout=juce::AudioProcessorValueTreeState::ParameterLayout;
    static Layout makeLayout();
    nv::Params snapshot() const;
    void load(int,bool);
    void enqueue(int);
    void publish();
    std::array<std::atomic<float>*,16> controls{};
    std::atomic<int> program{0},count{0},answer{0},last{-1};
    std::atomic<float> frequency{0};
    std::atomic<double> clockBpm{72};
    std::array<std::atomic<juce::uint32>,5> keys{};
    std::atomic<bool> replaceFlag{false},kill{false},clearKeys{false};
    juce::AbstractFifo fifo{256};
    int events[256]{};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NeuravitProcessor)
};
