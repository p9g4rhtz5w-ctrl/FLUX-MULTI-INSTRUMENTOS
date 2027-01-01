#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Amp, cabinet, mic, efectos, modulacion, slide y master.
class Rack : public juce::Component
{
public:
    explicit Rack (FluxProcessor&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    FluxProcessor& proc;
    juce::Image amp, cab, mic;
    std::array<juce::Slider, 9> knobs;
    juce::Slider volume, pan, time, amount;
    juce::ComboBox mode, curve;
    juce::ToggleButton on { "ON" };
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::vector<std::unique_ptr<SA>> sliderLinks;
    std::unique_ptr<juce::ParameterAttachment> modeLink, curveLink, onLink;
};
}
