#pragma once
#include "PianoRoll.h"

namespace flux
{
// Parte baja de Play: Piano Roll pequeno, curva de automatizacion y exportacion.
class LowerArea : public juce::Component
{
public:
    LowerArea (FluxProcessor&, RollState&);
    void refresh();
    void paint (juce::Graphics&) override;
private:
    FluxProcessor& proc;
    RollState& st;
    PianoRoll roll;
    ExportPanel exporter;
};
}
