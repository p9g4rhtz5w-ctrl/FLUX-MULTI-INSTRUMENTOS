#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// Estado de edicion compartido por el editor pequeno y el grande.
struct RollState
{
    std::set<int> selected;
    std::vector<Note> clipboard;
    double snap = 0.25;
    float zoomX = 1.0f, rowH = 16.0f;
    int lane = 0;
};

class Grid : public juce::Component
{
public:
    Grid (FluxProcessor&, RollState&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed (const juce::KeyPress&) override;
    bool automation = false;

    void copy();   void paste();   void duplicate();   void erase();
    void quantise();   void transpose (int);   void toggleSlide();

private:
    static constexpr int keyW = 70, rulerH = 18;
    float beatW (const Sequence& s) const  { return (float) (getWidth() - keyW) / (float) s.beats() * st.zoomX; }
    float xFor (const Sequence& s, double beat) const { return keyW + (float) beat * beatW (s) - scrollX; }
    double beatAt (const Sequence& s, int x) const    { return ((float) (x - keyW) + scrollX) / beatW (s); }
    int pitchAt (int y) const              { return topNote - (int) ((float) (y - rulerH) / st.rowH); }
    float yFor (int pitch) const           { return rulerH + (float) (topNote - pitch) * st.rowH; }
    double snapped (double b) const        { return st.snap > 0 ? std::floor (b / st.snap + 0.5) * st.snap : b; }
    int noteUnder (const Sequence&, juce::Point<int>) const;

    FluxProcessor& proc;
    RollState& st;
    int topNote = 76;
    float scrollX = 0;
    Sequence before;
    int dragNote = -1, dragPoint = -1;
    bool resizing = false;
    juce::Rectangle<int> box;
};

// Editor de Slide de la nota seleccionada, con curva dibujable.
class SlideEditor : public juce::Component
{
public:
    SlideEditor (FluxProcessor&, RollState&);
    void refresh();
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override  { draw (e); }
    void mouseDrag (const juce::MouseEvent& e) override  { draw (e); }
private:
    juce::Rectangle<int> plot() const   { return { 14, 260, getWidth() - 28, getHeight() - 274 }; }
    void apply (std::function<void (Note&)>);
    void draw (const juce::MouseEvent&);
    FluxProcessor& proc;
    RollState& st;
    juce::ToggleButton on { "Slide en la nota" };
    std::array<juce::Slider, 5> sliders;    // amount, time, start, target, velocity
    juce::ComboBox curve;
};

class PianoRoll : public juce::Component
{
public:
    PianoRoll (FluxProcessor&, RollState&, bool compact);
    void refresh();
    void resized() override;
    void paint (juce::Graphics&) override;
private:
    FluxProcessor& proc;
    RollState& st;
    const bool compact;
    Grid grid;
    SlideEditor slideEditor;
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    juce::TextButton* add (const juce::String&, int width, std::function<void()>);
    std::vector<int> widths;
    juce::TextButton* automationButton = nullptr;
    juce::ComboBox snap, lane, bars;
    juce::Slider bpm;
    juce::ToggleButton follow { "Sync DAW" };
};

class ExportPanel : public juce::Component
{
public:
    ExportPanel (FluxProcessor&, bool compact);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override  { dragging = false; }
    ExportOptions options() const;
private:
    juce::Rectangle<int> dragZone() const;
    void render();
    FluxProcessor& proc;
    const bool compact;
    juce::TextButton renderButton { "Render Audio (WAV)" }, folder { "Abrir carpeta" };
    juce::ComboBox bits, rate;
    juce::ToggleButton tail { "Cola de efectos" };
    juce::TextEditor name;
    juce::String message;
    bool dragging = false;
};
}
