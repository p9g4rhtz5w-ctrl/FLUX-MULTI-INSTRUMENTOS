#include "Rack.h"
#include "BinaryData.h"

namespace flux
{
namespace
{
    const int knobX[] = { 517, 579, 641, 703, 765, 835, 897, 959, 1021 };
}

Rack::Rack (FluxProcessor& p) : proc (p)
{
    amp = juce::ImageCache::getFromMemory (BinaryData::amp_png, BinaryData::amp_pngSize);
    cab = juce::ImageCache::getFromMemory (BinaryData::cab_png, BinaryData::cab_pngSize);
    mic = juce::ImageCache::getFromMemory (BinaryData::mic_png, BinaryData::mic_pngSize);

    auto link = [this] (juce::Slider& s, const char* id, juce::Slider::SliderStyle style, juce::Rectangle<int> bounds)
    {
        s.setSliderStyle (style);
        s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s.setBounds (bounds);
        addAndMakeVisible (s);
        sliderLinks.push_back (std::make_unique<SA> (proc.params, id, s));
        s.setDoubleClickReturnValue (true, proc.params.getParameter (id)->convertFrom0to1 (proc.params.getParameter (id)->getDefaultValue()));
    };
    const char* ids[] = { "reverb", "delay", "chorus", "flanger", "phaser", "cutoff", "reso", "envamt", "pitch" };
    for (size_t i = 0; i < 9; ++i)
        link (knobs[i], ids[i], juce::Slider::RotaryHorizontalVerticalDrag, { knobX[i] - 27, 38, 54, 54 });
    link (volume, "volume", juce::Slider::RotaryHorizontalVerticalDrag, { 1349, 34, 76, 76 });
    link (pan, "pan", juce::Slider::RotaryHorizontalVerticalDrag, { 1459, 34, 76, 76 });
    link (time, "slidetime", juce::Slider::LinearBar, { 1190, 83, 100, 20 });
    link (amount, "slideamount", juce::Slider::LinearBar, { 1190, 106, 100, 20 });

    for (auto* s : { &time, &amount })
    {
        s->setTextBoxStyle (juce::Slider::TextBoxLeft, false, 100, 20);
        s->setColour (juce::Slider::trackColourId, col::violet.withAlpha (0.5f));
    }
    time.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " ms"; };
    amount.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + " %"; };
    time.updateText();
    amount.updateText();

    mode.addItemList ({ "Legato", "Canal 2", "Todas" }, 1);
    curve.addItemList ({ "Linear", "Smooth", "Fast", "Exponential", "Custom" }, 1);
    mode.setBounds (1190, 37, 100, 20);
    curve.setBounds (1190, 60, 100, 20);
    on.setBounds (1236, 4, 60, 24);
    for (auto* c : std::initializer_list<juce::Component*> { &mode, &curve, &on }) addAndMakeVisible (c);

    auto combo = [this] (juce::ComboBox& box, const char* id)
    {
        auto a = std::make_unique<juce::ParameterAttachment> (*proc.params.getParameter (id),
                     [&box] (float v) { box.setSelectedItemIndex ((int) v, juce::dontSendNotification); });
        a->sendInitialUpdate();
        auto* raw = a.get();
        box.onChange = [&box, raw] { raw->setValueAsCompleteGesture ((float) box.getSelectedItemIndex()); };
        return a;
    };
    modeLink = combo (mode, "slidemode");
    curveLink = combo (curve, "slidecurve");
    onLink = std::make_unique<juce::ParameterAttachment> (*proc.params.getParameter ("slideon"),
                 [this] (float v) { on.setToggleState (v > 0.5f, juce::dontSendNotification); });
    onLink->sendInitialUpdate();
    on.onClick = [this] { onLink->setValueAsCompleteGesture (on.getToggleState() ? 1.0f : 0.0f); };
}

// Origen local: (0, 452) de la referencia.
void Rack::paint (juce::Graphics& g)
{
    const juce::Rectangle<int> panels[] = { { 13, 0, 161, 128 }, { 177, 0, 169, 128 }, { 347, 0, 131, 128 },
                                            { 483, 0, 316, 128 }, { 803, 0, 251, 128 }, { 1062, 0, 239, 133 },
                                            { 1307, 0, 352, 133 } };
    const char* titles[] = { "AMP", "CABINET", "MIC", "EFFECTS", "MODULATION", "SLIDE", "MASTER" };
    for (int i = 0; i < 7; ++i)
    {
        drawPanel (g, panels[i]);
        drawText (g, titles[i], panels[i].withHeight (30), 14.0f, col::text, juce::Justification::centred, true);
    }

    const bool guitar = proc.patch()[model] > 0.5f && proc.patch()[model] < 1.5f && proc.patch()[noAmp] < 0.5f;
    g.setOpacity (guitar ? 1.0f : 0.3f);
    g.drawImageAt (amp, 35, 31);
    g.drawImageAt (cab, 221, 31);
    g.drawImageAt (mic, 380, 29);
    g.setOpacity (1.0f);
    const char* ids[] = { "ampmodel", "cab", "mic" };
    for (int i = 0; i < 3; ++i)
    {
        const auto text = guitar ? proc.params.getParameter (ids[i])->getCurrentValueAsText() : juce::String ("Solo electrica");
        drawText (g, text, panels[i].withTrimmedTop (102), 14.0f, guitar ? col::text : col::dim, juce::Justification::centred, true);
    }

    const char* names[] = { "Reverb", "Delay", "Chorus", "Flanger", "Phaser", "Cutoff", "Resonance", "Filter Env", "Pitch" };
    for (int i = 0; i < 9; ++i)
        drawText (g, names[i], { knobX[i] - 32, 96, 64, 18 }, 12.5f, col::text, juce::Justification::centred);

    const char* slide[] = { "Mode:", "Curve:", "Time:", "Amount:" };
    for (int i = 0; i < 4; ++i)
        drawText (g, slide[i], { 1076, 37 + i * 23, 80, 20 }, 14.0f, col::dim.brighter());

    drawText (g, "Volume", { 1347, 108, 80, 18 }, 14.0f, col::text, juce::Justification::centred);
    drawText (g, "Pan", { 1457, 108, 80, 18 }, 14.0f, col::text, juce::Justification::centred);
    drawMeter (g, { 1571, 30, 11, 92 }, proc.peakL);
    drawMeter (g, { 1589, 30, 11, 92 }, proc.peakR);
}

void Rack::mouseDown (const juce::MouseEvent& e)
{
    const juce::Rectangle<int> zones[] = { { 13, 0, 161, 128 }, { 177, 0, 169, 128 }, { 347, 0, 131, 128 } };
    const char* ids[] = { "ampmodel", "cab", "mic" };
    const int sizes[] = { 4, 3, 3 };
    for (int i = 0; i < 3; ++i)
        if (zones[i].contains (e.getPosition()))
            proc.setValue (ids[i], (float) (((int) proc.value (ids[i]) + 1) % sizes[i]));
    repaint();
}
}
