#pragma once
#include "Theme.h"
#include "../PluginProcessor.h"

namespace flux
{
// EDIT: todos los parametros del sonido y de los efectos.
class EditPage : public juce::Component
{
public:
    explicit EditPage (FluxProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
private:
    struct Control { juce::Slider slider; int field = -1; int column = 0, row = 0, group = 0; juce::String label;
                     std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment; };
    FluxProcessor& proc;
    std::vector<std::unique_ptr<Control>> controls;
    Control& add (const juce::String& label, int column);
    std::array<int, 4> rows {};
    std::array<juce::ComboBox, 3> waves;       // osc1, osc2, vocal
};

// STORE: instalar expansiones locales (no hay tienda en linea).
class StorePage : public juce::Component
{
public:
    explicit StorePage (FluxProcessor&);
    void paint (juce::Graphics&) override;
private:
    void choose (bool folder);
    FluxProcessor& proc;
    juce::TextButton zip { "Instalar expansion (.zip)" }, dir { "Instalar desde carpeta" },
                     open { "Abrir mis bibliotecas" }, rescan { "Volver a buscar" };
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String message;
};
}
