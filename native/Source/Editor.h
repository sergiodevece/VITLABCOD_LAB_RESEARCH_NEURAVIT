#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
class NeuravitProcessor;

class NeuravitEditor final : public juce::AudioProcessorEditor
{
public:
    explicit NeuravitEditor (NeuravitProcessor&);
    ~NeuravitEditor() override;
    void resized() override;
    void paint (juce::Graphics&) override;

private:
    class Panel;
    std::unique_ptr<Panel> panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeuravitEditor)
};
